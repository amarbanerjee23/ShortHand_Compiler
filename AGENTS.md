# AGENTS.md

This repository uses a phased linting guardrail for Python scripts, shell scripts, and GitHub Actions workflows. All linters run in strict mode (non-zero exit on errors) on changed files, allowlisted clean directories, and all workflow files.

## Local Setup

Install `pre-commit` and enable the repository git hooks:

```bash
pip install pre-commit
pre-commit install
```

To run the underlying linters directly without `pre-commit`, install the pinned versions used in `.github/workflows/lint.yml`:

- `ruff==0.17.8` (configured by `ruff.toml` for `scripts/`, `experiments/`, and `tests/` with rules `E9`, `F`, `B`, `PLW1510`, `BLE001`)
- `shellcheck` (Ubuntu package `shellcheck`)
- `actionlint` `v1.7.12`

## Local Verification Commands

Run these commands locally before opening or updating a pull request. They match `.github/workflows/lint.yml` verbatim.

### 1. Pre-commit hooks (changed files)

```bash
pre-commit run --files <changed_file_1> <changed_file_2>
```

### 2. Python linting (`ruff`)

Check allowlisted clean paths and any changed Python files under `scripts/`, `experiments/`, or `tests/`:

```bash
ruff check tests/ai_benchmark
ruff check --force-exclude <changed_python_file.py>
```

### 3. Shell script linting (`shellcheck`)

Check allowlisted clean shell scripts and any changed `.sh` files:

```bash
shellcheck scripts/check_action_pinning.sh scripts/install_ci_ubuntu_packages.sh tests/security/*.sh
shellcheck <changed_script.sh>
```

### 4. GitHub Actions workflow linting (`actionlint`)

Run across all files in `.github/workflows/`:

```bash
actionlint -no-color \
  -ignore 'unexpected key "queue" for "concurrency" section' \
  -ignore 'shellcheck reported issue in this script: SC2129:style:' \
  -ignore 'shellcheck reported issue in this script: SC2155:warning:' \
  .github/workflows/*.yml
```

### 5. GitHub Actions pinning and CI hygiene guards

Every external GitHub Action in `.github/workflows/*.yml` must be pinned to an immutable 40-hex commit SHA:

```bash
bash scripts/check_action_pinning.sh
bash scripts/check_ci_status_hygiene.sh
```

## Expanding Repo-Wide Strict Coverage

When cleaning legacy files in a directory under `scripts/`, `experiments/`, or `tests/`:

1. Fix all `ruff` or `shellcheck` errors in that directory.
2. Add the directory path to `RUFF_ALLOWLIST` or `SHELLCHECK_ALLOWLIST` in `.github/workflows/lint.yml`.
3. Verify the allowlisted check passes locally before opening a pull request.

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
