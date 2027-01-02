#include <iostream>
#include <sstream>
#ifdef SHORTHAND_HAS_MLIR
#include "semantic_ir/SemanticIRBuilder.h"
#include "enterprise/EnterpriseValues.h"
#include "ShortHand/Conversion/Lowering.h"
#include "aot/PrepareAot.h"
#endif
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <optional>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "./ast/AST.h"
#include "./ast/ModuleAST.h"
#include "./module/ModuleResolver.h"
#include "./parser/ParserLimits.h"
#include "./parser/ParseSession.h"
#include "./visitors/AST_Printer.h"
#include "./visitors/DiagnosticCodes.h"
#include "./visitors/Interpreter.h"
#include "./visitors/IR_Generator.h"
#include "./visitors/SemanticAnalyzer.h"
#include "./evidence/EvidenceEmitter.h"
#include "./enterprise/EnterpriseLanguage.h"

namespace fs = std::filesystem;
namespace diag = shorthand::diagnostics;
namespace shmod = shorthand::modules;

FILE *flex_output = nullptr;
FILE *bison_output = nullptr;
const char *shorthand_source_path = nullptr;

extern "C" FILE *yyin;
extern "C" int yyparse();
extern "C" void shorthand_release_scanner_strings();
extern "C" void shorthand_reset_scanner_location();
extern void yyrestart(FILE *input_file);
AST_PROGRAM * main_program;
AST_MODULE_PREAMBLE * main_module_preamble;

struct ParsedSourceUnit {
    std::string source_path;
    AST_PROGRAM *program = nullptr;
    AST_MODULE_PREAMBLE *preamble = nullptr;
};

struct CliOptions {
    bool has_output = false;
    std::string output_path;
    std::optional<int> opt_level;
    std::optional<std::string> mcpu;
    std::optional<std::string> mattr;
    std::optional<IR_Generator::FpContractMode> fp_contract;
    std::optional<double> aot_cost_threshold;
};

static void print_usage() {
    fprintf(stderr, "Correct usage: short_hand filename "
                    "[parse|enterprise-check|module-info|module-graph|package-sbom|lock|run|print|"
                    "compile|compile-veda|compile-bc|compile-native|emit-mlir|compile-mlir|compile-"
                    "aot|compile-hybrid|evidence|c3eco-report|c3eco-check|c3eco-workbook|c3eco-"
                    "migrate] [--output file] [--aot-cost-threshold ratio] [-O0|-O1|-O2|-O3] "
                    "[-mcpu=<native|cpu>] [-mattr=<features>] [-ffp-contract=<fast|on|off>]\n");
}

static bool parse_fp_contract_value(const std::string &val, IR_Generator::FpContractMode &out) {
    if (val == "fast") {
        out = IR_Generator::FpContractMode::Fast;
        return true;
    }
    if (val == "on") {
        out = IR_Generator::FpContractMode::On;
        return true;
    }
    if (val == "off") {
        out = IR_Generator::FpContractMode::Off;
        return true;
    }
    return false;
}

static bool parse_cli_options(int argc, char *argv[], CliOptions &opts, std::string &error) {
    for (int i = 3; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--output") {
            if (i + 1 >= argc) {
                error = "Missing file argument after --output.";
                return false;
            }
            opts.has_output = true;
            opts.output_path = argv[++i];
        } else if (arg == "-O0") {
            opts.opt_level = 0;
        } else if (arg == "-O1") {
            opts.opt_level = 1;
        } else if (arg == "-O2") {
            opts.opt_level = 2;
        } else if (arg == "-O3") {
            opts.opt_level = 3;
        } else if (arg.rfind("-O", 0) == 0) {
            error = "Invalid optimization level '" + arg + "'. Expected -O0, -O1, -O2, or -O3.";
            return false;
        } else if (arg == "-mcpu") {
            if (i + 1 >= argc || argv[i + 1][0] == '\0') {
                error = "Missing CPU name after -mcpu.";
                return false;
            }
            opts.mcpu = argv[++i];
        } else if (arg.rfind("-mcpu=", 0) == 0) {
            std::string val = arg.substr(6);
            if (val.empty()) {
                error = "Empty CPU name in -mcpu=.";
                return false;
            }
            opts.mcpu = val;
        } else if (arg == "-mattr") {
            if (i + 1 >= argc || argv[i + 1][0] == '\0') {
                error = "Missing feature list after -mattr.";
                return false;
            }
            opts.mattr = argv[++i];
        } else if (arg.rfind("-mattr=", 0) == 0) {
            std::string val = arg.substr(7);
            if (val.empty()) {
                error = "Empty feature list in -mattr=.";
                return false;
            }
            opts.mattr = val;
        } else if (arg == "-ffp-contract") {
            if (i + 1 >= argc) {
                error = "Missing value after -ffp-contract. Expected fast, on, or off.";
                return false;
            }
            IR_Generator::FpContractMode mode{};
            if (!parse_fp_contract_value(argv[++i], mode)) {
                error = std::string("Invalid -ffp-contract value '") + argv[i] +
                        "'. Expected fast, on, or off.";
                return false;
            }
            opts.fp_contract = mode;
        } else if (arg.rfind("-ffp-contract=", 0) == 0) {
            std::string val = arg.substr(14);
            IR_Generator::FpContractMode mode{};
            if (!parse_fp_contract_value(val, mode)) {
                error = "Invalid -ffp-contract value '" + val + "'. Expected fast, on, or off.";
                return false;
            }
            opts.fp_contract = mode;
        } else if (arg == "--aot-cost-threshold") {
            if (opts.aot_cost_threshold.has_value() || i + 1 >= argc) {
                error = "Invalid or duplicate --aot-cost-threshold argument.";
                return false;
            }
            char *end = nullptr;
            const double val = std::strtod(argv[++i], &end);
            if (!end || *end != '\0' || !std::isfinite(val) || val < 0.0) {
                error = "Invalid --aot-cost-threshold value.";
                return false;
            }
            opts.aot_cost_threshold = val;
        } else {
            error = "Invalid argument: " + arg;
            return false;
        }
    }
    return true;
}

static bool configure_ir_generator(IR_Generator &gen, const CliOptions &opts) {
    if (opts.opt_level.has_value())
        gen.setOptLevel(*opts.opt_level);
    if (opts.mcpu.has_value())
        gen.setTargetCpu(*opts.mcpu);
    if (opts.mattr.has_value())
        gen.setTargetFeatures(*opts.mattr);
    if (opts.fp_contract.has_value())
        gen.setFpContractMode(*opts.fp_contract);
    std::string target_err;
    if (!gen.validateTargetOptions(target_err)) {
        fprintf(stderr, "error: %s\n", target_err.c_str());
        return false;
    }
    return true;
}

static bool supported_mode(const std::string &mode) {
    return mode == "emit-mlir" || mode == "compile-mlir" || mode == "compile-aot" || mode == "compile-hybrid" || mode == "parse" || mode == "enterprise-check" || mode == "module-info" || mode == "module-graph" || mode == "package-sbom" || mode == "lock" ||
           mode == "run" || mode == "print" || mode == "compile" || mode == "compile-veda" || mode == "compile-bc" ||
           mode == "compile-native" || mode == "evidence" || mode == "c3eco-report" ||
           mode == "c3eco-check" || mode == "c3eco-workbook" || mode == "c3eco-migrate";
}

static void cleanup_parser_resources() {
    shorthand_release_scanner_strings();
    if (flex_output) {
        fclose(flex_output);
        flex_output = nullptr;
    }
    if (bison_output) {
        fclose(bison_output);
        bison_output = nullptr;
    }
    if (yyin) {
        fclose(yyin);
        yyin = nullptr;
    }
}

static int finish_with(int status) {
    cleanup_parser_resources();
    return status;
}

static bool validate_regular_file_size(const char *path) {
    std::uint64_t source_size = 0;
#ifdef _WIN32
    struct _stat64 source_stat {};
    if (::_stat64(path, &source_stat) != 0 || (source_stat.st_mode & _S_IFREG) == 0 ||
        source_stat.st_size < 0)
        return true;
    source_size = static_cast<std::uint64_t>(source_stat.st_size);
#else
    struct stat source_stat {};
    if (::stat(path, &source_stat) != 0 || !S_ISREG(source_stat.st_mode) || source_stat.st_size < 0)
        return true;
    source_size = static_cast<std::uint64_t>(source_stat.st_size);
#endif
    if (shorthand::parser::validateSourceBytes(source_size))
        return true;
    shorthand::parser::emitParserGuardFailure(path, 1, 1, 1, 1);
    return false;
}

static void emit_module_error(const std::string &source_path,
                              const std::string &code,
                              const std::string &message) {
    if (!source_path.empty()) std::cerr << source_path << ":1:1: ";
    std::cerr << "error: [" << code << "] " << message << " [range 1:1-1:1]\n";
}

static bool source_date_epoch_timestamp(std::string &timestamp) {
    const char *raw = std::getenv("SOURCE_DATE_EPOCH");
    if (raw == nullptr || *raw == '\0') return false;
    for (const char *digit = raw; *digit != '\0'; ++digit)
        if (*digit < '0' || *digit > '9') return false;
    errno = 0;
    char *end = nullptr;
    const unsigned long long seconds = std::strtoull(raw, &end, 10);
    if (errno != 0 || end == raw || *end != '\0' ||
        seconds > static_cast<unsigned long long>(std::numeric_limits<std::time_t>::max())) return false;
    const std::time_t epoch = static_cast<std::time_t>(seconds);
    std::tm utc{};
#if defined(_WIN32)
    if (gmtime_s(&utc, &epoch) != 0) return false;
#else
    if (gmtime_r(&epoch, &utc) == nullptr) return false;
#endif
    char rendered[21]{};
    if (std::strftime(rendered, sizeof(rendered), "%Y-%m-%dT%H:%M:%SZ", &utc) == 0U) return false;
    timestamp = rendered;
    return true;
}

static bool parse_source_unit(const std::string &path, ParsedSourceUnit &out) {
    if (!validate_regular_file_size(path.c_str())) return false;

    shorthand_source_path = path.c_str();
    main_program = nullptr;
    main_module_preamble = nullptr;
    shorthand_reset_scanner_location();

    yyin = fopen(path.c_str(), "r");
    if (!yyin) {
        fprintf(stderr, "Could not open source file: %s\n", path.c_str());
        return false;
    }
    yyrestart(yyin);
    const int return_val = yyparse();
    fclose(yyin);
    yyin = nullptr;
    if (return_val || shorthand::parser::hasParserGuardFailure() || main_program == nullptr) return false;

    out.source_path = path;
    out.program = main_program;
    out.preamble = main_module_preamble;
    return true;
}

static shmod::ModuleUnitDescriptor descriptor_for(const ParsedSourceUnit &unit) {
    shmod::ModuleUnitDescriptor descriptor;
    descriptor.source_path = unit.source_path;
    if (unit.preamble == nullptr) return descriptor;
    descriptor.module_name = unit.preamble->moduleName();
    for (const AST_IMPORT_DECLARATION &import_decl : unit.preamble->imports())
        descriptor.imports.push_back(import_decl.path);
    return descriptor;
}

static std::string package_for(const ParsedSourceUnit &unit) {
    if (unit.preamble == nullptr || !unit.preamble->hasPackage()) return std::string();
    return unit.preamble->packageName();
}

static bool load_module_graph(const ParsedSourceUnit &entry,
                              shmod::ModuleResolver &resolver,
                              std::map<std::string, ParsedSourceUnit> &parsed_units,
                              std::map<std::string, shmod::ModuleUnitDescriptor> &descriptors,
                              std::vector<std::string> &ordered_modules,
                              std::string &code,
                              std::string &message) {
    if (!resolver.loadForEntry(entry.source_path, code, message)) return false;

    shmod::ModuleUnitDescriptor entry_descriptor = descriptor_for(entry);
    if (!resolver.validateUnitIdentity(entry_descriptor, package_for(entry), code, message)) return false;
    const std::string entry_module = entry_descriptor.module_name;
    parsed_units[entry_module] = entry;
    descriptors[entry_module] = entry_descriptor;

    std::set<std::string> expanded;
    std::set<std::string> expanding;
    std::function<bool(const std::string &)> expand = [&](const std::string &module_name) -> bool {
        if (expanded.count(module_name) != 0U) return true;
        if (expanding.count(module_name) != 0U) return true;
        expanding.insert(module_name);

        const std::vector<std::string> imports = descriptors[module_name].imports;
        for (const std::string &import_name : imports) {
            if (parsed_units.count(import_name) == 0U) {
                std::string dependency_path;
                if (!resolver.resolveModule(import_name, dependency_path, code, message)) return false;
                ParsedSourceUnit dependency;
                if (!parse_source_unit(dependency_path, dependency)) {
                    code = diag::ModuleIdentityMismatch;
                    message = "failed to parse resolved module source: " + dependency_path;
                    return false;
                }
                shmod::ModuleUnitDescriptor dependency_descriptor = descriptor_for(dependency);
                if (dependency_descriptor.module_name != import_name) {
                    code = diag::ModuleIdentityMismatch;
                    message = "import " + import_name + " resolved to source declaring module " + dependency_descriptor.module_name;
                    return false;
                }
                if (!resolver.validateUnitIdentity(dependency_descriptor, package_for(dependency), code, message))
                    return false;
                parsed_units[import_name] = dependency;
                descriptors[import_name] = dependency_descriptor;
            }
            if (!expand(import_name)) return false;
        }

        expanding.erase(module_name);
        expanded.insert(module_name);
        return true;
    };

    if (!expand(entry_module)) return false;
    return resolver.topologicalOrder(descriptors, entry_module, ordered_modules, code, message);
}

static bool validate_graph_symbols(const std::map<std::string, ParsedSourceUnit> &units,
                                   const std::vector<std::string> &ordered_modules,
                                   std::string &code,
                                   std::string &message) {
    std::map<std::string, std::set<std::string>> module_symbols;
    for (const std::string &module_name : ordered_modules) {
        const ParsedSourceUnit &unit = units.at(module_name);
        const SemanticAnalyzer::ModuleExports exports =
            SemanticAnalyzer::collectModuleExports(unit.program, module_name, false);
        std::set<std::string> symbols;
        for (const auto &entry : exports.functions)
            symbols.insert(entry.first);
        for (const auto &entry : exports.globals)
            symbols.insert(entry.first);
        for (const auto &entry : exports.composites)
            symbols.insert(entry.first);
        module_symbols[module_name] = std::move(symbols);
    }

    for (const std::string &module_name : ordered_modules) {
        const ParsedSourceUnit &unit = units.at(module_name);
        if (unit.preamble == nullptr)
            continue;

        std::map<std::string, std::string> alias_owners;
        std::map<std::string, std::string> unqualified_owners;
        for (const std::string &symbol : module_symbols[module_name])
            unqualified_owners[symbol] = module_name;

        for (const AST_IMPORT_DECLARATION &import_decl : unit.preamble->imports()) {
            if (!import_decl.alias.empty()) {
                auto existing_alias = alias_owners.find(import_decl.alias);
                if (existing_alias != alias_owners.end()) {
                    code = diag::ModuleSymbolCollision;
                    message = "duplicate import alias `" + import_decl.alias + "` in module " +
                              module_name + " between " + existing_alias->second + " and " +
                              import_decl.path;
                    return false;
                }
                alias_owners[import_decl.alias] = import_decl.path;
                continue;
            }
            auto dep_it = module_symbols.find(import_decl.path);
            if (dep_it == module_symbols.end())
                continue;
            for (const std::string &symbol : dep_it->second) {
                auto existing = unqualified_owners.find(symbol);
                if (existing != unqualified_owners.end() && existing->second != import_decl.path) {
                    code = diag::ModuleSymbolCollision;
                    message = "package graph symbol collision for `" + symbol + "` between " +
                              existing->second + " and " + import_decl.path +
                              " (use an import alias to disambiguate)";
                    return false;
                }
                unqualified_owners[symbol] = import_decl.path;
            }
        }
    }
    return true;
}

static bool analyze_module_graph(const std::map<std::string, ParsedSourceUnit> &units,
                                 const std::map<std::string, shmod::ModuleUnitDescriptor> &descriptors,
                                 const std::vector<std::string> &ordered_modules) {
    (void)descriptors;
    const bool mangle_symbols = ordered_modules.size() > 1U;
    std::map<std::string, SemanticAnalyzer::ModuleExports> all_exports;
    for (const std::string &module_name : ordered_modules) {
        all_exports[module_name] = SemanticAnalyzer::collectModuleExports(
            units.at(module_name).program, module_name, mangle_symbols);
    }

    bool failed = false;
    for (const std::string &module_name : ordered_modules) {
        const ParsedSourceUnit &unit = units.at(module_name);
        std::map<std::string, std::string> alias_to_module;
        std::vector<std::string> unaliased_imports;
        if (unit.preamble != nullptr) {
            for (const AST_IMPORT_DECLARATION &import_decl : unit.preamble->imports()) {
                if (!import_decl.alias.empty())
                    alias_to_module[import_decl.alias] = import_decl.path;
                else
                    unaliased_imports.push_back(import_decl.path);
            }
        }
        SemanticAnalyzer semantic;
        semantic.setModuleContext(module_name, mangle_symbols, alias_to_module, unaliased_imports,
                                  all_exports, true);
        semantic.diagnostics.setSourceFile(unit.source_path);
        unit.program->accept(semantic);
        if (semantic.diagnostics.hasDiagnostics()) semantic.diagnostics.print();
        if (semantic.diagnostics.hasErrors()) failed = true;
    }
    return !failed;
}

static void add_imported_programs(IR_Generator &generator,
                                  const std::map<std::string, ParsedSourceUnit> &units,
                                  const std::vector<std::string> &ordered_modules,
                                  const std::string &entry_module) {
    for (const std::string &module_name : ordered_modules) {
        if (module_name == entry_module) continue;
        generator.addLibraryProgram(units.at(module_name).program);
    }
}

static void add_imported_programs(Interpreter &interpreter,
                                  const std::map<std::string, ParsedSourceUnit> &units,
                                  const std::vector<std::string> &ordered_modules,
                                  const std::string &entry_module) {
    for (const std::string &module_name : ordered_modules) {
        if (module_name == entry_module) continue;
        const ParsedSourceUnit &unit = units.at(module_name);
        interpreter.addLibraryProgram(unit.program, unit.source_path);
    }
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        print_usage();
        return 1;
    }

    CliOptions cli_opts;
    std::string cli_error;
    if (!parse_cli_options(argc, argv, cli_opts, cli_error)) {
        fprintf(stderr, "error: %s\n", cli_error.c_str());
        print_usage();
        return 1;
    }

    std::string mode(argv[2]);
    if (!supported_mode(mode)) {
        fprintf(stderr, "Unsupported mode: %s\n", argv[2]);
        print_usage();
        return 1;
    }
    if (cli_opts.aot_cost_threshold && mode != "compile-aot" && mode != "compile-hybrid") {
        fprintf(stderr, "--aot-cost-threshold is only valid with compile-aot or compile-hybrid.\n");
        print_usage();
        return 1;
    }

#ifndef SHORTHAND_HAS_MLIR
    if (mode == "emit-mlir" || mode == "compile-mlir" || mode == "compile-aot" || mode == "compile-hybrid") {
        std::cerr << "error: [SHD6002] MLIR commands require an SDK built with SHORTHAND_BUILD_MLIR=ON\n";
        return 1;
    }
#endif

#ifdef SHORTHAND_HAS_MLIR
    if (mode == "emit-mlir" || mode == "compile-mlir" || mode == "compile-aot" || mode == "compile-hybrid") {
        shorthand::parser::resetParserGuard();
        if (!validate_regular_file_size(argv[1])) return 1;
        if (shorthand::enterprise::isValueSource(argv[1])) {
            std::cerr << "warning: [SHD9001] `shorthand.enterprise_language.v2` value mode is a "
                         "legacy compatibility surface; use unified core `.short` composite syntax "
                         "(`record`, `enum`, `option`, `result`, `slice`) instead.\n";
            shorthand::semantic_ir::ProgramIR program;
            std::string error;
            unsigned line = 1;
            std::ostringstream generated;
            if (!shorthand::enterprise::lowerValueSource(argv[1], program, error, line) ||
                ((mode == "compile-aot" || mode == "compile-hybrid") &&
                 !shorthand::aot::prepare(program, mode == "compile-hybrid", error,
                                          cli_opts.aot_cost_threshold)) ||
                !shorthand::lowering::emitProgram(program, generated, mode != "emit-mlir", error)) {
                std::cerr << argv[1] << ':' << line << ":1: error: [SHD6002] " << error << '\n';
                return 1;
            }
            if (cli_opts.has_output) {
                std::ofstream out(cli_opts.output_path, std::ios::binary);
                out << generated.str();
                if (!out.good()) { std::cerr << "Could not write MLIR compilation output\n"; return 1; }
            } else
                std::cout << generated.str();
            return 0;
        }
    }
#endif

    if (mode == "enterprise-check") {
        shorthand::parser::resetParserGuard();
        if (!validate_regular_file_size(argv[1])) return 1;
        std::cerr << "warning: [SHD9001] `enterprise-check` and `shorthand.enterprise_language.v2` "
                     "are legacy compatibility surfaces; use unified core `.short` composite "
                     "syntax (`record`, `enum`, `option`, `result`, `slice`) instead.\n";
        shorthand::enterprise::ValidationSummary summary;
        std::string code;
        std::string message;
        std::size_t line = 1;
        if (!shorthand::enterprise::validateSourceFile(argv[1], summary, code, message, line)) {
            fprintf(stderr,
                    "%s:%zu:1: error: [%s] %s [range %zu:1-%zu:1]\n",
                    argv[1], line, code.c_str(), message.c_str(), line, line);
            return 1;
        }
        if (cli_opts.has_output) {
            std::ofstream out(cli_opts.output_path);
            if (!out) {
                fprintf(stderr, "Could not open output file: %s\n", cli_opts.output_path.c_str());
                return 1;
            }
            shorthand::enterprise::writeSummaryJson(summary, out);
            out << '\n';
            if (!out.good()) {
                fprintf(stderr, "Could not write output file: %s\n", cli_opts.output_path.c_str());
                return 1;
            }
        } else {
            shorthand::enterprise::writeSummaryJson(summary, std::cout);
            std::cout << '\n';
        }
        return 0;
    }

    std::error_code path_error;
    std::string path = fs::weakly_canonical(fs::path(argv[1]), path_error).generic_string();
    if (path_error || path.empty()) path = argv[1];
    std::string base_filename = path.substr(path.find_last_of("/\\") + 1);
    std::string::size_type const p(base_filename.find_last_of('.'));
    std::string file_without_extension = base_filename.substr(0, p);

    // Declared before the graph and all visitors so their AST references remain
    // valid until they finish, including on early-error returns.
    shorthand::parser::ParseSession parse_session;
    ParsedSourceUnit entry;
    if (!parse_source_unit(path, entry)) return finish_with(1);

    if (mode == "parse") return finish_with(0);

    if (mode == "module-info") {
        if (entry.preamble == nullptr) {
            fprintf(stderr, "Module AST scaffold was not initialized.\n");
            return finish_with(1);
        }
        entry.preamble->writeJson(std::cout);
        std::cout << '\n';
        return finish_with(0);
    }

    const bool has_module_contract = entry.preamble != nullptr && entry.preamble->hasAnyDeclaration();
    std::map<std::string, ParsedSourceUnit> parsed_units;
    std::map<std::string, shmod::ModuleUnitDescriptor> descriptors;
    std::vector<std::string> ordered_modules;
    shmod::ModuleResolver resolver;
    std::string module_code;
    std::string module_message;
    std::string entry_module;

    if (has_module_contract) {
        if (!load_module_graph(entry, resolver, parsed_units, descriptors, ordered_modules,
                               module_code, module_message)) {
            emit_module_error(path, module_code, module_message);
            return finish_with(1);
        }
        entry_module = descriptor_for(entry).module_name;
        if (!validate_graph_symbols(parsed_units, ordered_modules, module_code, module_message)) {
            emit_module_error(path, module_code, module_message);
            return finish_with(1);
        }

        if (mode == "lock") {
            if (!resolver.writeLockfile(descriptors, entry_module, module_code, module_message)) {
                emit_module_error(path, module_code, module_message);
                return finish_with(1);
            }
            std::cout << resolver.lockfilePath() << '\n';
            return finish_with(0);
        }

        if (mode == "module-graph") {
            std::string lock_status = "not_generated";
            if (fs::exists(fs::path(resolver.lockfilePath()))) {
                if (!resolver.verifyLockfile(descriptors, entry_module, module_code, module_message)) {
                    emit_module_error(path, module_code, module_message);
                    return finish_with(1);
                }
                lock_status = "verified";
            }
            resolver.writeGraphJson(descriptors, ordered_modules, entry_module, lock_status, std::cout);
            std::cout << '\n';
            return finish_with(0);
        }

        if (!resolver.verifyLockfile(descriptors, entry_module, module_code, module_message)) {
            emit_module_error(path, module_code, module_message);
            return finish_with(1);
        }
        if (mode == "package-sbom") {
            if (resolver.manifest().format != "shorthand.package.v2") {
                emit_module_error(path, diag::ModuleManifestInvalid,
                                  "package-sbom requires shorthand.package.v2");
                return finish_with(1);
            }
            std::string created_timestamp;
            if (!source_date_epoch_timestamp(created_timestamp)) {
                emit_module_error(path, diag::ModuleSbomReproducibility,
                                  "package-sbom requires a valid non-negative SOURCE_DATE_EPOCH");
                return finish_with(1);
            }
            if (cli_opts.has_output) {
                std::ofstream out(cli_opts.output_path);
                if (!out) {
                    fprintf(stderr, "Could not open output file: %s\n",
                            cli_opts.output_path.c_str());
                    return finish_with(1);
                }
                resolver.writePackageSbom(created_timestamp, out);
                out << '\n';
                if (!out.good()) {
                    fprintf(stderr, "Could not write output file: %s\n",
                            cli_opts.output_path.c_str());
                    return finish_with(1);
                }
            } else {
                resolver.writePackageSbom(created_timestamp, std::cout);
                std::cout << '\n';
            }
            return finish_with(0);
        }
        if (!analyze_module_graph(parsed_units, descriptors, ordered_modules)) return finish_with(1);
    } else {
        if (mode == "lock" || mode == "module-graph" || mode == "package-sbom") {
            emit_module_error(path, diag::ModuleIdentityMismatch,
                              "lock, module-graph and package-sbom modes require a package/module source unit");
            return finish_with(1);
        }
        SemanticAnalyzer semantic;
        semantic.diagnostics.setSourceFile(path);
        entry.program->accept(semantic);
        if (semantic.diagnostics.hasDiagnostics()) semantic.diagnostics.print();
        if (semantic.diagnostics.hasErrors()) return finish_with(1);
    }

#ifdef SHORTHAND_HAS_MLIR
    if (mode == "emit-mlir" || mode == "compile-mlir" || mode == "compile-aot" || mode == "compile-hybrid") {
        std::vector<std::pair<AST_PROGRAM *, std::string>> libraries;
        if (has_module_contract) for (const auto &name : ordered_modules) {
            if (name != entry_module) libraries.emplace_back(parsed_units.at(name).program, parsed_units.at(name).source_path);
        }
        shorthand::semantic_ir::ProgramIR program;
        SemanticIRBuilder bridge;
        std::string error;
        std::ostringstream generated;
        if (!bridge.build(libraries, entry.program, path, program, error) ||
            ((mode == "compile-aot" || mode == "compile-hybrid") &&
             !shorthand::aot::prepare(program, mode == "compile-hybrid", error,
                                      cli_opts.aot_cost_threshold)) ||
            !shorthand::lowering::emitProgram(program, generated, mode != "emit-mlir", error)) {
            std::cerr << path << ":1:1: error: [SHD6002] " << error << " [range 1:1-1:1]\n";
            return finish_with(1);
        }
        if (cli_opts.has_output) {
            std::ofstream out(cli_opts.output_path, std::ios::binary);
            out << generated.str();
            if (!out.good()) {
                std::cerr << "Could not write MLIR compilation output: " << cli_opts.output_path
                          << '\n';
                return finish_with(1);
            }
        } else
            std::cout << generated.str();
        return finish_with(0);
    }
#endif

    if(mode == "evidence" || mode == "c3eco-report" || mode == "c3eco-check" ||
       mode == "c3eco-workbook" || mode == "c3eco-migrate")
    {
        EvidenceEmitter emitter(path);
        if (cli_opts.has_output) {
            std::ofstream out(cli_opts.output_path);
            if (!out) {
                fprintf(stderr, "Could not open output file: %s\n", cli_opts.output_path.c_str());
                return finish_with(1);
            }
            if (mode == "c3eco-check") emitter.writeCheck(entry.program, out);
            else if (mode == "c3eco-workbook") emitter.writeWorkbookCsv(entry.program, out);
            else if (mode == "c3eco-migrate") emitter.writeProfileMigration(entry.program, out);
            else emitter.writeCandidateReport(entry.program, out);
        } else {
            if (mode == "c3eco-check") emitter.writeCheck(entry.program, std::cout);
            else if (mode == "c3eco-workbook") emitter.writeWorkbookCsv(entry.program, std::cout);
            else if (mode == "c3eco-migrate") emitter.writeProfileMigration(entry.program, std::cout);
            else emitter.writeCandidateReport(entry.program, std::cout);
        }
    }
    else if(mode == "run")
    {
        Interpreter interpreter(path);
        if (has_module_contract) add_imported_programs(interpreter, parsed_units, ordered_modules, entry_module);
        if (entry.program->accept(interpreter) != 0 || !interpreter.ok()) return finish_with(1);
    }
    else if(mode == "print")
    {
        AST_Printer t;
        entry.program->accept(t);
    }
    else if(mode == "compile" || mode == "compile-veda")
    {
        IR_Generator c;
        if (!configure_ir_generator(c, cli_opts))
            return finish_with(1);
        if (mode == "compile-veda") c.enableVedaInputSpecialization();
        c.setModuleName(file_without_extension);
        if (has_module_contract) add_imported_programs(c, parsed_units, ordered_modules, entry_module);
        entry.program->accept(c);
        if (c.hasExplicitOptLevel() && c.explicitOptLevel() > 0) {
            c.optimizeModuleForNative();
        }
        c.dump();
        if (!c.dumpBitcode()) return finish_with(1);
    }
    else if(mode == "compile-bc")
    {
        IR_Generator c;
        if (!configure_ir_generator(c, cli_opts))
            return finish_with(1);
        c.setModuleName(file_without_extension);
        if (has_module_contract) add_imported_programs(c, parsed_units, ordered_modules, entry_module);
        entry.program->accept(c);
        if (c.hasExplicitOptLevel() && c.explicitOptLevel() > 0) {
            c.optimizeModuleForNative();
        }
        if (!c.dumpBitcode()) return finish_with(1);
    }
    else if(mode == "compile-native")
    {
        IR_Generator c;
        c.setNativeMode(true);
        if (!configure_ir_generator(c, cli_opts))
            return finish_with(1);
        c.setModuleName(file_without_extension);
        if (has_module_contract) add_imported_programs(c, parsed_units, ordered_modules, entry_module);
        entry.program->accept(c);
        c.dump();
        if (!c.dumpNativeBinary())
        {
            fprintf(stderr, "Native build failed. Install llc/clang and retry.\n");
            return finish_with(1);
        }
    }
    return finish_with(0);
}
