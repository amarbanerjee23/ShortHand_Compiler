#!/usr/bin/env bash
set -euo pipefail
MODE="${1:-all}"
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/Compiler_new_ws/Short_Hand/build"
SHORT="${BUILD_DIR}/short_hand"
GREEN="${BUILD_DIR}/green_ai_tool"
pass=0; fail=0; warn=0
ok(){ printf 'PASS %s\n' "$*"; pass=$((pass+1)); }
bad(){ printf 'FAIL %s\n' "$*"; fail=$((fail+1)); }
warning(){ printf 'WARN %s\n' "$*"; warn=$((warn+1)); }
need_compiler(){ [[ -x "$SHORT" ]] || { warning "short_hand unavailable; compiler-backed $MODE tests environment-limited"; return 1; }; }
has_sanitizer_failure(){ grep -Eq 'AddressSanitizer|LeakSanitizer|UndefinedBehaviorSanitizer|runtime error:|SUMMARY:.*Sanitizer|Segmentation fault' "$1" 2>/dev/null; }
run_check(){ local label="$1"; shift; if "$@"; then ok "$label"; else bad "$label"; fi; }
run_green(){ [[ -x "$GREEN" ]] || { bad "green_ai_tool missing"; return; }; run_check green_ai bash "$ROOT_DIR/tests/green_ai/test_green_ai_tool.sh"; }
run_compiler_smoke(){
  need_compiler || return 0
  if "$SHORT" "$ROOT_DIR/Compiler_new_ws/Short_Hand/examples/greenai_report.short" run >/tmp/shorthand_smoke.out 2>/tmp/shorthand_smoke.err; then ok interpreter_greenai; else bad interpreter_greenai; fi
  if "$SHORT" "$ROOT_DIR/Compiler_new_ws/Short_Hand/examples/greenai_report.short" compile-bc >/tmp/shorthand_compile.out 2>/tmp/shorthand_compile.err; then ok compile_bitcode; else bad compile_bitcode; fi
}
run_codegen(){ if need_compiler; then run_check ai_metadata_ir env SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/tests/codegen/test_ai_metadata_ir.sh"; else warning "short_hand unavailable; codegen tests environment-limited"; fi; }
run_diagnostics(){ if need_compiler; then run_check source_diagnostics env SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/tests/diagnostics/test_source_diagnostics.sh"; else warning "short_hand unavailable; diagnostics tests environment-limited"; fi; }
run_negative(){
  need_compiler || return 0
  local parser_out=/tmp/shorthand_neg.out
  if "$SHORT" "$ROOT_DIR/tests/parser/invalid/missing_semicolon.short" run >"$parser_out" 2>&1; then
    bad parser_rejects_missing_semicolon
  elif has_sanitizer_failure "$parser_out"; then
    bad parser_missing_semicolon_sanitizer_failure
  else
    ok parser_rejects_missing_semicolon
  fi
  for case_file in "$ROOT_DIR"/tests/semantic/invalid/*.short; do
    case_name=$(basename "$case_file" .short)
    case_out="/tmp/shorthand_semantic_neg_${case_name}.out"
    if "$SHORT" "$case_file" run >"$case_out" 2>&1; then
      bad "semantic_rejects_${case_name}"
    elif has_sanitizer_failure "$case_out"; then
      bad "semantic_${case_name}_sanitizer_failure"
    else
      ok "semantic_rejects_${case_name}"
    fi
  done
}
run_parser_robustness(){
  need_compiler || return 0
  if [[ "$MODE" == "sanitize" ]]; then
    run_check parser_robustness_sanitized env SHORTHAND_BIN="$SHORT" SHORTHAND_PARSER_SANITIZER_MODE=1 bash "$ROOT_DIR/scripts/check_parser_robustness.sh"
  else
    run_check parser_robustness env SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/scripts/check_parser_robustness.sh"
  fi
}
run_modules(){ need_compiler || return 0; run_check module_ast_scaffold env SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/scripts/check_module_ast_scaffold.sh"; }
run_module_resolution(){
  need_compiler || return 0
  if bash "$ROOT_DIR/scripts/check_module_resolver_unit.sh" && SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/scripts/check_module_resolution.sh"; then
    ok module_resolution
  else
    bad module_resolution
  fi
}
run_ai(){
  if need_compiler; then
    run_check ai_runtime_fallback env SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/tests/ai_runtime/test_fallback.sh"
    run_check ai_interpreter_fail_fast env SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/tests/ai_runtime/test_interpreter_ai_fail_fast.sh"
    run_check ai_evidence_backend_fields env SHORTHAND_BIN="$SHORT" bash "$ROOT_DIR/tests/evidence/test_ai_evidence.sh"
    run_check onnxruntime_backend_execution_source bash "$ROOT_DIR/tests/ai_runtime/test_onnxruntime_backend_source.sh"
  else
    warning "short_hand unavailable; AI tests environment-limited"
  fi
}
run_ai_app(){
  if [[ -x "${BUILD_DIR}/short_ai_app" ]]; then
    if "${BUILD_DIR}/short_ai_app" missing.onnx "1" "0" >/tmp/shorthand_ai_app.out 2>&1; then
      bad ai_app_unexpected_success
    else
      ok ai_app_fallback_unavailable
    fi
  else
    warning "short_ai_app unavailable; optional AI app tests environment-limited"
  fi
}
case "$MODE" in
  unit) run_green; run_check module_resolver_unit bash "$ROOT_DIR/scripts/check_module_resolver_unit.sh" ;;
  compiler) run_compiler_smoke; run_modules; run_module_resolution ;;
  sanitize) run_compiler_smoke; run_codegen; run_diagnostics; run_negative; run_parser_robustness; run_modules; run_module_resolution; run_ai ;;
  all) run_compiler_smoke; run_parser_robustness; run_modules; run_module_resolution ;;
  llvm) run_compiler_smoke; run_codegen; run_module_resolution ;;
  negative) run_negative; run_parser_robustness; run_modules; run_module_resolution ;;
  ai) run_ai ;;
  ai_app) run_ai_app ;;
  *) run_green; run_compiler_smoke; run_codegen; run_diagnostics; run_negative; run_parser_robustness; run_modules; run_module_resolution; run_ai ;;
esac
printf 'Summary: pass=%d fail=%d warning=%d\n' "$pass" "$fail" "$warn"
[[ "$fail" -eq 0 ]]
