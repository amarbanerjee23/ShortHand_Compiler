#include "IR_Generator.h"

bool IR_Generator::addLibraryProgram(AST_PROGRAM *program) {
    if (program == nullptr) return false;
    if (program->decl_block != nullptr) {
        for (const auto &entry : program->decl_block->typed_arrays) {
            library_poisoned_arrays.insert(entry.resolved_symbol.empty() ? entry.name
                                                                         : entry.resolved_symbol);
        }
    }
    emitting_global_declarations = true;
    if (program->decl_block != nullptr) program->decl_block->accept(*this);
    emitting_global_declarations = false;
    if (program->functions != nullptr) program->functions->accept(*this);
    return true;
}
