# ruff: noqa: F821
import os
import shlex
import lit.formats

config.name = "ShortHandMLIR"
config.test_format = lit.formats.ShTest(False)
config.suffixes = [".mlir", ".test"]
config.test_source_root = os.path.normpath(os.path.join(config.shorthand_source, "test"))
config.test_exec_root = os.path.normpath(os.path.join(config.shorthand_binary, "test"))
for name in ("PATH", "LD_LIBRARY_PATH", "DYLD_LIBRARY_PATH", "SDKROOT", "VIRTUAL_ENV",
             "ASAN_OPTIONS", "UBSAN_OPTIONS",
             "SYSTEMROOT", "COMSPEC", "TEMP", "TMP", "PATHEXT"):
    if name in os.environ:
        config.environment[name] = os.environ[name]
exe = ".exe" if os.name == "nt" else ""
def _norm(path):
    return os.path.normpath(path).replace("\\", "/")
config.substitutions += [
    ("%shorthand-opt", shlex.quote(_norm(os.path.join(config.shorthand_binary, "shorthand-opt" + exe)))),
    ("%FileCheck", shlex.quote(_norm(config.filecheck))),
    ("%python", shlex.quote(_norm(config.python))),
    ("%example", shlex.quote(_norm(os.path.join(config.shorthand_source, "examples", "ai_greenai_pipeline.mlir")))),
]
