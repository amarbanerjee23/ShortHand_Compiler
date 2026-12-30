# AGENTS.md

## C++ Formatting Policy

All modified C++ lines under `Compiler_new_ws/Short_Hand/src/` must conform to the repository root `.clang-format` specification (LLVM style, 4-space indentation, 100-column limit, `SortIncludes: false`).

Generated parser/lexer files (`lex.yy.c`, `parser.tab.cc`, `parser.tab.hh`) are excluded from formatting checks. Do not reformat untouched legacy files outside your diff.

### Local Commands

- **Diff-scoped format check (default, matches CI):**
  ```bash
  bash scripts/check_cpp_format.sh
  ```
  Or via the compiler `Makefile`:
  ```bash
  make -C Compiler_new_ws/Short_Hand/src format-check
  ```
  To check against a specific base commit or commit range:
  ```bash
  bash scripts/check_cpp_format.sh <base_ref> [head_ref]
  ```

- **Apply formatting fixes to modified lines:**
  ```bash
  # Format staged changes:
  git-clang-format

  # Format all changes relative to a base ref (for example origin/master or HEAD~1):
  git-clang-format origin/master
  ```

- **Full-tree strict check (legacy audit):**
  ```bash
  CLANG_FORMAT_STRICT=1 make -C Compiler_new_ws/Short_Hand/src format-check
  ```

- **Run the format-checker self-test:**
  ```bash
  bash tests/ci/test_check_cpp_format.sh
  ```

Both `clang-format` and `git-clang-format` are required; missing tools fail the check with a non-zero exit code.
