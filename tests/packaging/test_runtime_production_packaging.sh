#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
WORK_DIR="$(mktemp -d)"
BUILD_DIR="${WORK_DIR}/build"
INSTALL_DIR="${WORK_DIR}/install"
CONSUMER_DIR="${WORK_DIR}/consumer"
CONSUMER_BUILD_DIR="${WORK_DIR}/consumer-build"
CURRENT_STAGE="initialization"

cleanup() {
  rm -rf "${WORK_DIR}"
}

on_error() {
  local status=$?
  echo "FAIL production packaging stage=${CURRENT_STAGE} line=${BASH_LINENO[0]} command=${BASH_COMMAND}" >&2
  exit "${status}"
}

trap cleanup EXIT
trap on_error ERR

stage() {
  CURRENT_STAGE="$1"
  printf 'PACKAGING_STAGE %s\n' "${CURRENT_STAGE}"
}

stage configure
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="${INSTALL_DIR}" \
  -DSHORTHAND_BUILD_TESTING=OFF

stage build-artifacts
# Installation consumes the complete configured SDK. Build its default target
# so newly installed libraries cannot be omitted by a second target inventory.
cmake --build "${BUILD_DIR}" --parallel 2

stage install-artifacts
cmake --install "${BUILD_DIR}"

require_installed() {
  local pattern="$1"
  local match
  match="$(find "${INSTALL_DIR}" -path "${pattern}" -print -quit)"
  if [[ -z "${match}" ]]; then
    echo "error: missing installed path matching ${pattern}" >&2
    find "${INSTALL_DIR}" -maxdepth 5 -print >&2 || true
    exit 1
  fi
  printf 'FOUND %s\n' "${match#"${INSTALL_DIR}/"}"
}

stage verify-installed-files
require_installed '*/include/shorthand/runtime/ShorthandRuntime.h'
require_installed '*/include/shorthand/runtime/AIRuntimeBridgeAdapter.h'
require_installed '*/include/shorthand/ai_runtime/AI_Types.h'
require_installed '*/include/shorthand/abi/shorthand_runtime_abi_v1.h'
require_installed '*/include/shorthand/abi/shorthand_core_ffi_v1.h'
require_installed '*/include/shorthand/core/ShorthandCore.hpp'
require_installed '*/include/shorthand/serving/ServingRuntime.h'
require_installed '*/include/shorthand/aot/AotSupport.h'
require_installed '*/libshorthand_aot_support.a'
require_installed '*/libshorthand_runtime.a'
require_installed '*/libshorthand_ai_bridge.a'
require_installed '*/libshorthand_core.a'
require_installed '*/libshorthand_serving.a'
require_installed '*/bin/shorthand_lsp'
require_installed '*/bin/shorthand_serving_worker'
require_installed '*/bin/shorthand_c3eco_measure'
require_installed '*/bin/shorthand_c3eco_lifecycle_boundary'
require_installed '*/share/shorthand/schemas/c3eco_lifecycle_cloud_boundary_v1.schema.json'
require_installed '*/share/shorthand/docs/c3eco_lifecycle_cloud_boundary.md'
require_installed '*/bin/shorthand_c3eco_assess'
require_installed '*/bin/shorthand_c3eco_audit'
require_installed '*/bin/shorthand_ai_qualify'
require_installed '*/share/shorthand/schemas/ai_application_config_v1.schema.json'
require_installed '*/share/shorthand/docs/ai_application_qualification.md'
require_installed '*/share/shorthand/schemas/ai_comparison_policy_v1.schema.json'
require_installed '*/share/shorthand/docs/ai_comparison_measurement.md'
require_installed '*/share/shorthand/schemas/ai_cpu_qualification_config_v1.schema.json'
require_installed '*/share/shorthand/docs/ai_cpu_energy_qualification.md'
require_installed '*/share/shorthand/schemas/c3eco/auditor_bundle_v1.schema.json'
require_installed '*/share/shorthand/docs/c3eco_auditor_bundle.md'
require_installed '*/share/shorthand/docs/c3eco_independent_pilot.md'
require_installed '*/share/shorthand/tools/release_closeout.py'
require_installed '*/share/shorthand/docs/release_claims_closeout.md'
require_installed '*/share/shorthand/docs/release_closeout_ledger.json'
require_installed '*/share/shorthand/schemas/release/release_closeout_v1.schema.json'
require_installed '*/share/shorthand/schemas/release/release_closeout_ledger_v1.schema.json'
SHORTHAND_RELEASE_CLOSEOUT_TOOL="${INSTALL_DIR}/share/shorthand/tools/release_closeout.py" \
  bash "${ROOT_DIR}/scripts/check_release_closeout.sh"
for schema in independent_pilot pilot_trust pilot_run pilot_operations pilot_verification; do
  require_installed "*/share/shorthand/schemas/c3eco/${schema}_v1.schema.json"
done
require_installed '*/bin/shorthand_prometheus_adapter'
require_installed '*/bin/shorthand_otlp_exporter'
require_installed '*/ShortHandConfig.cmake'
require_installed '*/ShortHandConfigVersion.cmake'
require_installed '*/ShortHandTargets.cmake'
require_installed '*/shorthand-runtime.pc'
require_installed '*/shorthand-ai-bridge.pc'
require_installed '*/shorthand-core.pc'

stage verify-installed-evidence-clis
MEASURE_CLI="$(find "${INSTALL_DIR}" -type f -name shorthand_c3eco_measure -print -quit)"
LIFECYCLE_CLI="$(find "${INSTALL_DIR}" -type f -name shorthand_c3eco_lifecycle_boundary -print -quit)"
ASSESS_CLI="$(find "${INSTALL_DIR}" -type f -name shorthand_c3eco_assess -print -quit)"
AUDIT_CLI="$(find "${INSTALL_DIR}" -type f -name shorthand_c3eco_audit -print -quit)"
if "${MEASURE_CLI}" >"${WORK_DIR}/measure-usage.out" 2>&1; then
  echo "error: installed measurement CLI accepted missing arguments" >&2
  exit 1
fi
grep -Fq 'usage: shorthand_c3eco_measure' "${WORK_DIR}/measure-usage.out"
if "${LIFECYCLE_CLI}" >"${WORK_DIR}/lifecycle-usage.out" 2>&1; then
  echo "error: installed lifecycle boundary CLI accepted missing arguments" >&2
  exit 1
fi
grep -Fq 'usage: shorthand_c3eco_lifecycle_boundary' "${WORK_DIR}/lifecycle-usage.out"
if "${ASSESS_CLI}" >"${WORK_DIR}/assess-usage.out" 2>&1; then
  echo "error: installed assessment CLI accepted missing arguments" >&2
  exit 1
fi
grep -Fq 'usage: shorthand_c3eco_assess' "${WORK_DIR}/assess-usage.out"
if "${AUDIT_CLI}" >"${WORK_DIR}/audit-usage.out" 2>&1; then
  echo "error: installed auditor CLI accepted missing arguments" >&2
  exit 1
fi
grep -Fq 'usage: shorthand_c3eco_audit' "${WORK_DIR}/audit-usage.out"

RUNTIME_SHARED="$(find "${INSTALL_DIR}" -type f \( \
  -name 'libshorthand_runtime.so.1.1.0' -o \
  -name 'libshorthand_runtime.1.1.0.dylib' -o \
  -name 'shorthand_runtime.dll' \) -print -quit)"
BRIDGE_SHARED="$(find "${INSTALL_DIR}" -type f \( \
  -name 'libshorthand_ai_bridge.so.1.1.0' -o \
  -name 'libshorthand_ai_bridge.1.1.0.dylib' -o \
  -name 'shorthand_ai_bridge.dll' \) -print -quit)"
CORE_SHARED="$(find "${INSTALL_DIR}" -type f \( \
  -name 'libshorthand_core.so.1.0.0' -o \
  -name 'libshorthand_core.1.0.0.dylib' -o \
  -name 'shorthand_core.dll' \) -print -quit)"

if [[ -z "${RUNTIME_SHARED}" ]]; then
  echo "error: versioned shared runtime artifact is missing" >&2
  exit 1
fi
if [[ -z "${BRIDGE_SHARED}" ]]; then
  echo "error: versioned shared AI bridge artifact is missing" >&2
  exit 1
fi
if [[ -z "${CORE_SHARED}" ]]; then
  echo "error: versioned shared core artifact is missing" >&2
  exit 1
fi

stage verify-soname
if command -v readelf >/dev/null 2>&1 && [[ "${RUNTIME_SHARED}" == *.so.* ]]; then
  readelf -d "${RUNTIME_SHARED}" > "${WORK_DIR}/runtime-readelf.txt"
  readelf -d "${BRIDGE_SHARED}" > "${WORK_DIR}/bridge-readelf.txt"
  readelf -d "${CORE_SHARED}" > "${WORK_DIR}/core-readelf.txt"
  grep -Eq 'SONAME.*libshorthand_runtime\.so\.1' "${WORK_DIR}/runtime-readelf.txt"
  grep -Eq 'SONAME.*libshorthand_ai_bridge\.so\.1' "${WORK_DIR}/bridge-readelf.txt"
  grep -Eq 'SONAME.*libshorthand_core\.so\.1' "${WORK_DIR}/core-readelf.txt"
fi

if command -v nm >/dev/null 2>&1 && [[ "${CORE_SHARED}" == *.so.* ]]; then
  nm -D --defined-only "${CORE_SHARED}" | awk '{print $3}' | grep '^short_core_' | LC_ALL=C sort \
    >"${WORK_DIR}/shared-core-symbols.txt"
  diff -u "${ROOT_DIR}/abi/core_ffi_public_symbols_v1.txt" "${WORK_DIR}/shared-core-symbols.txt"
fi

stage verify-exported-symbols
if command -v nm >/dev/null 2>&1 && [[ "${RUNTIME_SHARED}" == *.so.* ]]; then
  nm -D --defined-only "${RUNTIME_SHARED}" > "${WORK_DIR}/runtime-nm.txt"
  awk '{print $3}' "${WORK_DIR}/runtime-nm.txt" | grep '^short_' | sort -u \
    > "${WORK_DIR}/shared-runtime-symbols.txt" || true
  if ! diff -u "${ROOT_DIR}/abi/runtime_public_symbols_v1.txt" "${WORK_DIR}/shared-runtime-symbols.txt"; then
    echo "error: shared runtime public symbols differ from the frozen ABI manifest" >&2
    exit 1
  fi
  awk '{print $3}' "${WORK_DIR}/runtime-nm.txt" | grep '^shimpl_' \
    > "${WORK_DIR}/private-runtime-symbols.txt" || true
  if [[ -s "${WORK_DIR}/private-runtime-symbols.txt" ]]; then
    echo "error: private shimpl symbols leaked from the shared runtime" >&2
    cat "${WORK_DIR}/private-runtime-symbols.txt" >&2
    exit 1
  fi
fi

stage create-consumers
mkdir -p "${CONSUMER_DIR}"
cat > "${CONSUMER_DIR}/aot_consumer.cpp" <<'CPP'
#include <aot/AotSupport.h>
int main() {
    float output[2]={9.0f,9.0f}, workspace[2]={2.0f,3.0f};
    if(sh_aot_v1_prepare(nullptr,2,output,2,workspace,2,2,2)!=1) return 60;
    if(output[0]!=9.0f || output[1]!=9.0f) return 61;
    if(sh_aot_v1_commit(output,2,workspace,2)!=0) return 62;
    return output[0]==2.0f && output[1]==3.0f ? 0 : 63;
}
CPP

cat > "${CONSUMER_DIR}/runtime_consumer.cpp" <<'CPP'
#include <runtime/ShorthandRuntime.h>

#include <cstring>

int main() {
    if (std::strcmp(short_runtime_abi_version(), "1.1.0") != 0) return 10;
    if (!short_runtime_is_abi_compatible(1, 0)) return 11;
    if (short_runtime_reset() != SHORTHAND_RUNTIME_OK) return 12;
    if (short_runtime_model_count() != 0) return 13;
    if (short_ai_register_tensor("input", "float", "1,4", "2", "4") != SHORTHAND_RUNTIME_OK) return 14;
    return short_runtime_tensor_count() == 1 ? 0 : 15;
}
CPP

cat > "${CONSUMER_DIR}/bridge_consumer.cpp" <<'CPP'
#include <runtime/AIRuntimeBridgeAdapter.h>

#include <cstring>

int main() {
    using namespace shorthand;
    if (std::strcmp(runtime_bridge::bridgeAdapterContractVersion(),
                    "shorthand.runtime.ai_runtime_execution_adapter.v1") != 0) return 20;
    if (runtime_bridge::runtimeStatusFromInferenceStatus(ai::InferenceStatus::Success) !=
        SHORTHAND_RUNTIME_OK) return 21;
    if (runtime_bridge::runtimeStatusFromInferenceStatus(ai::InferenceStatus::NotExecuted) !=
        SHORTHAND_RUNTIME_NOT_EXECUTED) return 22;
    return 0;
}
CPP

cat > "${CONSUMER_DIR}/core_c_consumer.c" <<'C'
#include <shorthand/abi/shorthand_core_ffi_v1.h>
#include <string.h>
int main(void) {
    short_core_string *value = 0;
    if (strcmp(short_core_abi_version(), "1.0.0") != 0) return 30;
    if (short_core_string_create("core", 4, &value) != SHORT_CORE_OK) return 31;
    short_core_string_destroy(value);
    return 0;
}
C

cat > "${CONSUMER_DIR}/core_cpp_consumer.cpp" <<'CPP'
#include <shorthand/core/ShorthandCore.hpp>
int main() {
    shorthand::core::v1::String value("core");
    return value.view() == "core" ? 0 : 40;
}
CPP

cat > "${CONSUMER_DIR}/serving_consumer.cpp" <<'CPP'
#include <serving/ServingRuntime.h>
#include <chrono>
#include <utility>
int main() {
    using namespace shorthand::serving;
    RuntimeLimits limits;
    limits.tenant_scope = "packaging";
    limits.worker_threads = 1;
    limits.queue_capacity = 2;
    limits.max_in_flight = 3;
    ServingRuntime runtime(limits, [](const Request &request, const CancellationToken &) {
        return HandlerResult::succeeded(request.payload);
    });
    Request request{"package-1", "packaging", "ok", std::chrono::milliseconds(500)};
    if (!runtime.submit(std::move(request)).accepted()) return 50;
    const ResultLookup result = runtime.wait("packaging", "package-1", std::chrono::seconds(1));
    if (result.status != LookupStatus::Ready || result.result.output != "ok") return 51;
    return runtime.shutdown(std::chrono::seconds(1)) ? 0 : 52;
}
CPP

cat > "${CONSUMER_DIR}/CMakeLists.txt" <<'CMAKE'
cmake_minimum_required(VERSION 3.16)
project(ShortHandInstalledConsumer LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(ShortHand 1 CONFIG REQUIRED)

add_executable(aot_static aot_consumer.cpp)
target_link_libraries(aot_static PRIVATE ShortHand::aot_support)

add_executable(runtime_static runtime_consumer.cpp)
target_link_libraries(runtime_static PRIVATE ShortHand::runtime)

add_executable(runtime_shared runtime_consumer.cpp)
target_link_libraries(runtime_shared PRIVATE ShortHand::runtime_shared)

add_executable(bridge_static bridge_consumer.cpp)
target_link_libraries(bridge_static PRIVATE ShortHand::ai_bridge)

add_executable(bridge_shared bridge_consumer.cpp)
target_link_libraries(bridge_shared PRIVATE ShortHand::ai_bridge_shared)

add_executable(core_c_static core_c_consumer.c)
set_target_properties(core_c_static PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(core_c_static PRIVATE ShortHand::core)

add_executable(core_c_shared core_c_consumer.c)
set_target_properties(core_c_shared PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(core_c_shared PRIVATE ShortHand::core_shared)

add_executable(core_cpp_static core_cpp_consumer.cpp)
target_link_libraries(core_cpp_static PRIVATE ShortHand::core)

add_executable(core_cpp_shared core_cpp_consumer.cpp)
target_link_libraries(core_cpp_shared PRIVATE ShortHand::core_shared)

add_executable(serving_static serving_consumer.cpp)
target_link_libraries(serving_static PRIVATE ShortHand::serving)
CMAKE

stage configure-cmake-consumers
cmake -S "${CONSUMER_DIR}" -B "${CONSUMER_BUILD_DIR}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="${INSTALL_DIR}"

stage build-cmake-consumers
cmake --build "${CONSUMER_BUILD_DIR}" --parallel 2

stage run-cmake-consumers
"${CONSUMER_BUILD_DIR}/aot_static"
"${CONSUMER_BUILD_DIR}/runtime_static"
"${CONSUMER_BUILD_DIR}/runtime_shared"
"${CONSUMER_BUILD_DIR}/bridge_static"
"${CONSUMER_BUILD_DIR}/bridge_shared"
"${CONSUMER_BUILD_DIR}/core_c_static"
"${CONSUMER_BUILD_DIR}/core_c_shared"
"${CONSUMER_BUILD_DIR}/core_cpp_static"
"${CONSUMER_BUILD_DIR}/core_cpp_shared"
"${CONSUMER_BUILD_DIR}/serving_static"

stage verify-installed-adapters
"${INSTALL_DIR}/bin/shorthand_prometheus_adapter" --help >"${WORK_DIR}/prometheus-help.txt"
grep -Fq -- '--listen ADDRESS' "${WORK_DIR}/prometheus-help.txt"
grep -Fq -- '--request-limit-bytes BYTES' "${WORK_DIR}/prometheus-help.txt"
"${INSTALL_DIR}/bin/shorthand_otlp_exporter" --help >"${WORK_DIR}/otlp-help.txt"
grep -Fq -- '--authorization-env NAME' "${WORK_DIR}/otlp-help.txt"
grep -Fq -- '--snapshot-limit-bytes BYTES' "${WORK_DIR}/otlp-help.txt"
"${INSTALL_DIR}/bin/shorthand_serving_worker" self-test >"${WORK_DIR}/serving-self-test.txt"
grep -Fq 'PASS serving worker self-test contract=shorthand.serving.runtime.v1' "${WORK_DIR}/serving-self-test.txt"

stage verify-pkg-config-consumers
if command -v pkg-config >/dev/null 2>&1; then
  PKGCONFIG_DIR="$(find "${INSTALL_DIR}" -type d -name pkgconfig -print -quit)"
  if [[ -z "${PKGCONFIG_DIR}" ]]; then
    echo "error: installed pkg-config directory is missing" >&2
    exit 1
  fi
  LIB_DIR="$(dirname "${PKGCONFIG_DIR}")"
  export PKG_CONFIG_PATH="${PKGCONFIG_DIR}${PKG_CONFIG_PATH:+:${PKG_CONFIG_PATH}}"

  [[ "$(pkg-config --modversion shorthand-runtime)" == "1.1.0" ]]
  [[ "$(pkg-config --modversion shorthand-ai-bridge)" == "1.1.0" ]]
  [[ "$(pkg-config --modversion shorthand-core)" == "1.0.0" ]]

  read -r -a RUNTIME_PC_FLAGS <<<"$(pkg-config --cflags --libs shorthand-runtime)"
  read -r -a BRIDGE_PC_FLAGS <<<"$(pkg-config --cflags --libs shorthand-ai-bridge)"
  read -r -a CORE_PC_FLAGS <<<"$(pkg-config --cflags --libs shorthand-core)"

  ${CXX:-c++} -std=c++17 "${CONSUMER_DIR}/runtime_consumer.cpp" \
    "${RUNTIME_PC_FLAGS[@]}" \
    -o "${WORK_DIR}/runtime-pkg-config"
  ${CXX:-c++} -std=c++17 "${CONSUMER_DIR}/bridge_consumer.cpp" \
    "${BRIDGE_PC_FLAGS[@]}" \
    -o "${WORK_DIR}/bridge-pkg-config"
  ${CXX:-c++} -std=c++17 "${CONSUMER_DIR}/core_cpp_consumer.cpp" \
    "${CORE_PC_FLAGS[@]}" \
    -o "${WORK_DIR}/core-pkg-config"
  ${CC:-cc} -std=c11 "${CONSUMER_DIR}/core_c_consumer.c" \
    "${CORE_PC_FLAGS[@]}" \
    -o "${WORK_DIR}/core-c-pkg-config"

  LD_LIBRARY_PATH="${LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" \
    DYLD_LIBRARY_PATH="${LIB_DIR}${DYLD_LIBRARY_PATH:+:${DYLD_LIBRARY_PATH}}" \
    "${WORK_DIR}/runtime-pkg-config"
  LD_LIBRARY_PATH="${LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" \
    DYLD_LIBRARY_PATH="${LIB_DIR}${DYLD_LIBRARY_PATH:+:${DYLD_LIBRARY_PATH}}" \
    "${WORK_DIR}/bridge-pkg-config"
  LD_LIBRARY_PATH="${LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" \
    DYLD_LIBRARY_PATH="${LIB_DIR}${DYLD_LIBRARY_PATH:+:${DYLD_LIBRARY_PATH}}" \
    "${WORK_DIR}/core-pkg-config"
  LD_LIBRARY_PATH="${LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" \
    DYLD_LIBRARY_PATH="${LIB_DIR}${DYLD_LIBRARY_PATH:+:${DYLD_LIBRARY_PATH}}" \
    "${WORK_DIR}/core-c-pkg-config"
fi

stage complete
echo "PASS production runtime AI bridge core FFI and serving packaging consumer gate"
