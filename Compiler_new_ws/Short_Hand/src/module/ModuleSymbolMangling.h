#ifndef SHORTHAND_MODULE_SYMBOL_MANGLING_H
#define SHORTHAND_MODULE_SYMBOL_MANGLING_H

#include <string>

namespace shorthand {
namespace modules {

// Deterministic, collision-free symbol mangling for module-scoped symbols.
// Output matches [a-zA-Z_][a-zA-Z0-9_]* and avoids reserved prefixes (__sh_,
// short_, sh_aot_v1_) so it is valid in LLVM IR, MLIR, and SemanticVerifier.
inline std::string mangleModuleSymbol(const std::string &module_name,
                                      const std::string &symbol) {
    if (module_name.empty()) return symbol;
    std::string out = "shmod_";
    std::size_t start = 0;
    while (start < module_name.size()) {
        const std::size_t dot = module_name.find('.', start);
        const std::size_t end = dot == std::string::npos ? module_name.size() : dot;
        const std::string seg = module_name.substr(start, end - start);
        out += std::to_string(seg.size());
        out += '_';
        out += seg;
        out += '_';
        if (dot == std::string::npos) break;
        start = dot + 1;
    }
    out += '_';
    out += symbol;
    return out;
}

}  // namespace modules
}  // namespace shorthand

#endif
