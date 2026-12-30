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
