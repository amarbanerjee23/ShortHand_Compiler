cmake_minimum_required(VERSION 3.16)
project(ShortHand VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()
option(SHORTHAND_ENABLE_ONNXRUNTIME "Enable ONNX Runtime backend" OFF)
option(SHORTHAND_AUTO_FETCH_ONNXRUNTIME "Auto-provision pinned ONNX Runtime CPU SDK when SHORTHAND_ENABLE_ONNXRUNTIME is ON and ONNXRUNTIME_ROOT is empty" ON)
option(SHORTHAND_ENABLE_TENSORRT "Enable TensorRT backend" OFF)
option(SHORTHAND_ENABLE_OPENVINO "Enable OpenVINO backend" OFF)
option(SHORTHAND_ENABLE_LIBTORCH "Enable LibTorch backend" OFF)
option(SHORTHAND_ENABLE_LLAMACPP "Enable llama.cpp backend" OFF)
option(SHORTHAND_ENABLE_OPENBLAS "Enable OpenBLAS backend" OFF)
option(SHORTHAND_STRICT_OPTIONAL_BACKENDS "Fail when an enabled optional backend root is missing" OFF)
option(SHORTHAND_BUILD_TESTING "Build and register ShortHand tests" ON)
option(SHORTHAND_BUILD_RUNTIME_PHASE_PROFILE "Build a separate diagnostic runtime archive (never a latency/energy control)" OFF)
option(SHORTHAND_BUILD_MLIR "Build the LLVM/MLIR 18 or 22 ShortHand dialect SDK" OFF)
option(SHORTHAND_BUILD_PROMETHEUS_ADAPTER "Build the Prometheus scrape endpoint host adapter" ON)
option(SHORTHAND_BUILD_OTLP_EXPORTER "Build the OTLP/HTTP exporter adapter" ON)
set(ONNXRUNTIME_ROOT "" CACHE PATH "ONNX Runtime root")
set(TENSORRT_ROOT "" CACHE PATH "TensorRT root")
set(CUDA_ROOT "" CACHE PATH "CUDA root")
set(OPENVINO_ROOT "" CACHE PATH "OpenVINO root")
set(LIBTORCH_ROOT "" CACHE PATH "LibTorch root")
set(LLAMACPP_ROOT "" CACHE PATH "llama.cpp root")
set(OPENBLAS_ROOT "" CACHE PATH "OpenBLAS root")
set(EIGEN_ROOT "" CACHE PATH "Eigen root")
function(shorthand_optional name enabled root outvar)
  if(${enabled} AND NOT ${root} STREQUAL "")
    set(${outvar} 1 PARENT_SCOPE)
  elseif(${enabled})
    if(SHORTHAND_STRICT_OPTIONAL_BACKENDS)
      message(FATAL_ERROR "${name} enabled but root is missing")
    else()
      message(WARNING "${name} enabled but root is missing; building unavailable stub")
      set(${outvar} 0 PARENT_SCOPE)
    endif()
  else()
    set(${outvar} 0 PARENT_SCOPE)
  endif()
endfunction()
if(SHORTHAND_ENABLE_ONNXRUNTIME AND ONNXRUNTIME_ROOT STREQUAL "")
  if(DEFINED ENV{ONNXRUNTIME_ROOT} AND NOT "$ENV{ONNXRUNTIME_ROOT}" STREQUAL "")
    file(TO_CMAKE_PATH "$ENV{ONNXRUNTIME_ROOT}" ONNXRUNTIME_ROOT)
  elseif(SHORTHAND_AUTO_FETCH_ONNXRUNTIME)
    if(DEFINED ENV{XDG_CACHE_HOME} AND NOT "$ENV{XDG_CACHE_HOME}" STREQUAL "")
      file(TO_CMAKE_PATH "$ENV{XDG_CACHE_HOME}/shorthand/onnxruntime-1.30.0" _shorthand_ort_cache)
    elseif(DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
      file(TO_CMAKE_PATH "$ENV{HOME}/.cache/shorthand/onnxruntime-1.30.0" _shorthand_ort_cache)
    elseif(DEFINED ENV{USERPROFILE} AND NOT "$ENV{USERPROFILE}" STREQUAL "")
      file(TO_CMAKE_PATH "$ENV{USERPROFILE}/.cache/shorthand/onnxruntime-1.30.0" _shorthand_ort_cache)
    else()
      set(_shorthand_ort_cache "${CMAKE_BINARY_DIR}/onnxruntime-1.30.0")
    endif()

    if(WIN32)
      set(_shorthand_ort_lib "${_shorthand_ort_cache}/lib/onnxruntime.dll")
    elseif(APPLE)
      set(_shorthand_ort_lib "${_shorthand_ort_cache}/lib/libonnxruntime.dylib")
    else()
      set(_shorthand_ort_lib "${_shorthand_ort_cache}/lib/libonnxruntime.so")
    endif()

    if(EXISTS "${_shorthand_ort_cache}/include/onnxruntime_cxx_api.h"
       AND EXISTS "${_shorthand_ort_cache}/LICENSE"
       AND EXISTS "${_shorthand_ort_cache}/ThirdPartyNotices.txt"
       AND EXISTS "${_shorthand_ort_cache}/VERSION_NUMBER"
       AND EXISTS "${_shorthand_ort_lib}")
      message(STATUS "Reusing cached ONNX Runtime CPU SDK at ${_shorthand_ort_cache}")
      set(ONNXRUNTIME_ROOT "${_shorthand_ort_cache}")
    else()
      find_program(_SHORTHAND_BASH_FOR_ORT bash)
      if(_SHORTHAND_BASH_FOR_ORT)
        message(STATUS "Auto-provisioning pinned ONNX Runtime CPU SDK at ${_shorthand_ort_cache}")
        execute_process(
          COMMAND "${_SHORTHAND_BASH_FOR_ORT}"
                  "${CMAKE_CURRENT_SOURCE_DIR}/scripts/install_ci_onnxruntime_cpu.sh"
                  "${_shorthand_ort_cache}"
          RESULT_VARIABLE _shorthand_ort_fetch_rc
        )
        if(_shorthand_ort_fetch_rc EQUAL 0)
          set(ONNXRUNTIME_ROOT "${_shorthand_ort_cache}")
        elseif(SHORTHAND_STRICT_OPTIONAL_BACKENDS)
          message(FATAL_ERROR "Failed to auto-provision ONNX Runtime CPU SDK (exit code ${_shorthand_ort_fetch_rc})")
        else()
          message(WARNING "Failed to auto-provision ONNX Runtime CPU SDK (exit code ${_shorthand_ort_fetch_rc}); building unavailable stub")
        endif()
      elseif(SHORTHAND_STRICT_OPTIONAL_BACKENDS)
        message(FATAL_ERROR "bash is required to auto-provision ONNX Runtime CPU SDK")
      else()
        message(WARNING "bash not found; cannot auto-provision ONNX Runtime CPU SDK, building unavailable stub")
      endif()
    endif()
  endif()
endif()
shorthand_optional("ONNX Runtime" SHORTHAND_ENABLE_ONNXRUNTIME "${ONNXRUNTIME_ROOT}" SHORTHAND_HAS_ONNXRUNTIME)
if(SHORTHAND_HAS_ONNXRUNTIME)
  include(cmake/ShortHandOnnxRuntime.cmake)
endif()
shorthand_optional("TensorRT" SHORTHAND_ENABLE_TENSORRT "${TENSORRT_ROOT}" SHORTHAND_HAS_TENSORRT)
shorthand_optional("OpenVINO" SHORTHAND_ENABLE_OPENVINO "${OPENVINO_ROOT}" SHORTHAND_HAS_OPENVINO)
shorthand_optional("LibTorch" SHORTHAND_ENABLE_LIBTORCH "${LIBTORCH_ROOT}" SHORTHAND_HAS_LIBTORCH)
shorthand_optional("llama.cpp" SHORTHAND_ENABLE_LLAMACPP "${LLAMACPP_ROOT}" SHORTHAND_HAS_LLAMACPP)
shorthand_optional("OpenBLAS" SHORTHAND_ENABLE_OPENBLAS "${OPENBLAS_ROOT}" SHORTHAND_HAS_OPENBLAS)
set(SHORTHAND_HAS_EIGEN 0)
if(NOT EIGEN_ROOT STREQUAL "")
  set(SHORTHAND_HAS_EIGEN 1)
endif()

find_package(BISON REQUIRED)
find_package(FLEX QUIET)
find_package(Threads REQUIRED)
find_package(OpenSSL 3.0 REQUIRED COMPONENTS Crypto)
if(OPENSSL_VERSION VERSION_GREATER_EQUAL "5.0")
  message(FATAL_ERROR "The auditor contract currently qualifies OpenSSL 3.x/4.x only")
endif()
find_program(LLVM_CONFIG llvm-config)
find_program(BASH_EXECUTABLE bash)
if(NOT BASH_EXECUTABLE)
  message(STATUS "bash not found; skipping optional Bash-driven validation and CTest targets")
endif()

if(LLVM_CONFIG)
execute_process(
  COMMAND ${LLVM_CONFIG} --cxxflags
  OUTPUT_VARIABLE LLVM_CXXFLAGS
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
execute_process(
  COMMAND ${LLVM_CONFIG} --ldflags --system-libs --libs core bitwriter
  OUTPUT_VARIABLE LLVM_LDFLAGS
  OUTPUT_STRIP_TRAILING_WHITESPACE
)
else()
  message(WARNING "llvm-config not found; short_hand target may require LLVM in full builds")
  set(LLVM_CXXFLAGS "")
  set(LLVM_LDFLAGS "")
endif()
separate_arguments(LLVM_CXXFLAGS NATIVE_COMMAND "${LLVM_CXXFLAGS}")
separate_arguments(LLVM_LDFLAGS NATIVE_COMMAND "${LLVM_LDFLAGS}")

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/Compiler_new_ws/Short_Hand/src)
set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
set(PARSER_SRC ${GENERATED_DIR}/parser.tab.cc)
set(PARSER_HDR ${GENERATED_DIR}/parser.tab.hh)
set(SCANNER_SRC ${GENERATED_DIR}/lex.yy.cpp)

add_custom_command(
  OUTPUT ${PARSER_SRC} ${PARSER_HDR}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${GENERATED_DIR}
  COMMAND ${BISON_EXECUTABLE} -Werror=conflicts-sr -Werror=conflicts-rr --debug -v -d
          ${SRC_DIR}/scanner_parser/parser.yy
          -o ${PARSER_SRC}
  DEPENDS ${SRC_DIR}/scanner_parser/parser.yy ${SRC_DIR}/ast/AST.h
  COMMENT "Generating ShortHand parser"
  VERBATIM
)

if(FLEX_EXECUTABLE)
add_custom_command(
  OUTPUT ${SCANNER_SRC}
  COMMAND ${FLEX_EXECUTABLE} -o ${SCANNER_SRC} ${SRC_DIR}/scanner_parser/scanner.ll
  DEPENDS ${SRC_DIR}/scanner_parser/scanner.ll ${PARSER_HDR}
  COMMENT "Generating ShortHand scanner"
  VERBATIM
)
else()
  set(SCANNER_SRC ${SRC_DIR}/lex.yy.c)
  message(WARNING "flex not found; using checked-in lex.yy.c")
endif()

if(BASH_EXECUTABLE)
  add_custom_target(shorthand_runtime_source_lowering
    COMMAND ${BASH_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/scripts/apply_external_runtime_to_ir_source.sh
            ${SRC_DIR}/visitors/IR_Generator.cpp
    DEPENDS ${SRC_DIR}/visitors/IR_Generator.cpp ${CMAKE_CURRENT_SOURCE_DIR}/scripts/apply_external_runtime_to_ir_source.sh
    COMMENT "Applying source-level external runtime lowering to IR_Generator.cpp"
    VERBATIM
  )
endif()

set_source_files_properties(
  ${PARSER_SRC}
  ${SCANNER_SRC}
  PROPERTIES GENERATED TRUE
)

set_source_files_properties(
  ${SCANNER_SRC}
  PROPERTIES LANGUAGE CXX
)

set(SHORTHAND_AI_RUNTIME_SOURCES
  ${SRC_DIR}/ai_runtime/AI_Runtime.cpp
  ${SRC_DIR}/ai_runtime/AI_Types.cpp
  ${SRC_DIR}/ai_runtime/AI_Telemetry.cpp
  ${SRC_DIR}/ai_runtime/AI_Backend.cpp
  ${SRC_DIR}/ai_runtime/backends/FallbackBackend.cpp
  ${SRC_DIR}/ai_runtime/backends/OnnxRuntimeBackend.cpp
  ${SRC_DIR}/ai_runtime/backends/TensorRTBackend.cpp
  ${SRC_DIR}/ai_runtime/backends/OpenVINOBackend.cpp
  ${SRC_DIR}/ai_runtime/backends/LibTorchBackend.cpp
  ${SRC_DIR}/ai_runtime/backends/LlamaCppBackend.cpp
)

set(SHORTHAND_RUNTIME_ABI_VERSION "1.1.0")
set(SHORTHAND_RUNTIME_API_VERSION "1.1.0")
set(SHORTHAND_RUNTIME_ABI_VERSION_MAJOR 1)
set(SHORTHAND_AI_BRIDGE_CONTRACT_VERSION "shorthand.runtime.ai_runtime_execution_adapter.v1")
set(SHORTHAND_CORE_FFI_ABI_VERSION "1.0.0")
set(SHORTHAND_CORE_FFI_ABI_VERSION_MAJOR 1)

set(SHORTHAND_RUNTIME_ABI_RENAMES
  short_runtime_reset=shimpl_runtime_reset
  short_runtime_model_count=shimpl_runtime_model_count
  short_runtime_tensor_count=shimpl_runtime_tensor_count
  short_runtime_contract_count=shimpl_runtime_contract_count
  short_runtime_measurement_count=shimpl_runtime_measurement_count
  short_runtime_infer_count=shimpl_runtime_infer_count
  short_runtime_infer_success_count=shimpl_runtime_infer_success_count
  short_runtime_infer_not_executed_count=shimpl_runtime_infer_not_executed_count
  short_runtime_infer_backend_unavailable_count=shimpl_runtime_infer_backend_unavailable_count
  short_runtime_infer_invalid_input_count=shimpl_runtime_infer_invalid_input_count
  short_runtime_last_infer_status=shimpl_runtime_last_infer_status
  short_runtime_last_infer_backend=shimpl_runtime_last_infer_backend
  short_runtime_last_infer_reason=shimpl_runtime_last_infer_reason
  short_runtime_last_infer_telemetry_json=shimpl_runtime_last_infer_telemetry_json
  short_runtime_infer_bridge_request_json=shimpl_runtime_infer_bridge_request_json
  short_runtime_observability_json=shimpl_runtime_observability_json
  short_runtime_prometheus_metrics=shimpl_runtime_prometheus_metrics
  short_runtime_otlp_spans_json=shimpl_runtime_otlp_spans_json
  short_ai_register_model=shimpl_ai_register_model
  short_ai_register_tensor=shimpl_ai_register_tensor
  short_greenai_register_contract=shimpl_greenai_register_contract
  short_greenai_record_measurement=shimpl_greenai_record_measurement
  short_ai_infer=shimpl_ai_infer
  short_ai_infer_f32=shimpl_ai_infer_f32
  short_ai_prepare_handle=shimpl_ai_prepare_handle
  short_ai_infer_f32_handle=shimpl_ai_infer_f32_handle
  short_ai_infer_legacy=shimpl_ai_infer_legacy
  shorthand_ai_infer_typed=shimpl_ai_infer_typed
)
set_source_files_properties(
  ${SRC_DIR}/runtime/ShorthandRuntime.cpp
  PROPERTIES COMPILE_DEFINITIONS "${SHORTHAND_RUNTIME_ABI_RENAMES}"
)

set(SHORTHAND_RUNTIME_SOURCES
  ${SRC_DIR}/runtime/ShorthandRuntime.cpp
  ${SRC_DIR}/runtime/RuntimeThreadSafeFacade.cpp
  ${SRC_DIR}/runtime/TensorLoader.cpp
)
set(SHORTHAND_AI_BRIDGE_SOURCES
  ${SRC_DIR}/runtime/AIRuntimeBridgeAdapter.cpp
  ${SRC_DIR}/ai_runtime/AI_Types.cpp
)

function(shorthand_configure_installable_target target export_name)
  target_compile_features(${target} PUBLIC cxx_std_17)
  target_include_directories(${target}
    PUBLIC
      $<BUILD_INTERFACE:${SRC_DIR}>
      $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/shorthand>
  )
  set_target_properties(${target} PROPERTIES EXPORT_NAME ${export_name})
endfunction()

# Standalone experimental AOT artifact support has no ONNX Runtime dependency.
add_library(shorthand_aot_support STATIC ${SRC_DIR}/aot/AotSupport.cpp)
shorthand_configure_installable_target(shorthand_aot_support aot_support)
if(NOT MSVC)
  target_compile_options(shorthand_aot_support PRIVATE -fno-fast-math -ffp-contract=off)
endif()

add_library(shorthand_runtime STATIC ${SHORTHAND_RUNTIME_SOURCES})
shorthand_configure_installable_target(shorthand_runtime runtime)
target_link_libraries(shorthand_runtime PUBLIC Threads::Threads)
set_target_properties(shorthand_runtime PROPERTIES OUTPUT_NAME shorthand_runtime)

add_library(shorthand_runtime_shared SHARED ${SHORTHAND_RUNTIME_SOURCES})
shorthand_configure_installable_target(shorthand_runtime_shared runtime_shared)
target_link_libraries(shorthand_runtime_shared PUBLIC Threads::Threads)
target_compile_definitions(shorthand_runtime_shared PRIVATE
  SHORTHAND_RUNTIME_SHARED=1
  SHORTHAND_RUNTIME_BUILDING_LIBRARY=1
)
set_target_properties(shorthand_runtime_shared PROPERTIES
  OUTPUT_NAME shorthand_runtime
  VERSION ${SHORTHAND_RUNTIME_ABI_VERSION}
  SOVERSION ${SHORTHAND_RUNTIME_ABI_VERSION_MAJOR}
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
)
if(WIN32)
  set_target_properties(shorthand_runtime_shared PROPERTIES OUTPUT_NAME shorthand_runtime_shared)
endif()

add_library(shorthand_ai_bridge STATIC ${SHORTHAND_AI_BRIDGE_SOURCES})
shorthand_configure_installable_target(shorthand_ai_bridge ai_bridge)
set_target_properties(shorthand_ai_bridge PROPERTIES OUTPUT_NAME shorthand_ai_bridge)

add_library(shorthand_ai_bridge_shared SHARED ${SHORTHAND_AI_BRIDGE_SOURCES})
shorthand_configure_installable_target(shorthand_ai_bridge_shared ai_bridge_shared)
set_target_properties(shorthand_ai_bridge_shared PROPERTIES
  OUTPUT_NAME shorthand_ai_bridge
  VERSION ${SHORTHAND_RUNTIME_ABI_VERSION}
  SOVERSION ${SHORTHAND_RUNTIME_ABI_VERSION_MAJOR}
)
if(WIN32)
  set_target_properties(shorthand_ai_bridge_shared PROPERTIES OUTPUT_NAME shorthand_ai_bridge_shared)
endif()

add_library(shorthand_core STATIC ${SRC_DIR}/core/ShorthandCore.cpp)
target_compile_features(shorthand_core PUBLIC cxx_std_17)
target_include_directories(shorthand_core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
set_target_properties(shorthand_core PROPERTIES EXPORT_NAME core OUTPUT_NAME shorthand_core)

add_library(shorthand_core_shared SHARED ${SRC_DIR}/core/ShorthandCore.cpp)
target_compile_features(shorthand_core_shared PUBLIC cxx_std_17)
target_include_directories(shorthand_core_shared PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_definitions(shorthand_core_shared
  PUBLIC SHORTHAND_CORE_SHARED=1
  PRIVATE SHORTHAND_CORE_BUILDING_LIBRARY=1
)
set_target_properties(shorthand_core_shared PROPERTIES
  EXPORT_NAME core_shared
  OUTPUT_NAME shorthand_core
  VERSION ${SHORTHAND_CORE_FFI_ABI_VERSION}
  SOVERSION ${SHORTHAND_CORE_FFI_ABI_VERSION_MAJOR}
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
)
if(WIN32)
  set_target_properties(shorthand_core_shared PROPERTIES OUTPUT_NAME shorthand_core_shared)
endif()

add_library(shorthand_serving STATIC ${SRC_DIR}/serving/ServingRuntime.cpp)
shorthand_configure_installable_target(shorthand_serving serving)
target_link_libraries(shorthand_serving PUBLIC Threads::Threads)
set_target_properties(shorthand_serving PROPERTIES OUTPUT_NAME shorthand_serving)

add_executable(shorthand_serving_worker
  ${SRC_DIR}/serving/ServingWorkerMain.cpp
)
target_compile_features(shorthand_serving_worker PRIVATE cxx_std_17)
target_link_libraries(shorthand_serving_worker PRIVATE shorthand_serving)

if(SHORTHAND_BUILD_PROMETHEUS_ADAPTER)
  add_executable(shorthand_prometheus_adapter
    ${SRC_DIR}/operations/PrometheusScrapeAdapter.cpp
  )
  target_include_directories(shorthand_prometheus_adapter PRIVATE ${SRC_DIR})
  target_link_libraries(shorthand_prometheus_adapter PRIVATE shorthand_runtime)
endif()

if(SHORTHAND_BUILD_OTLP_EXPORTER)
  add_executable(shorthand_otlp_exporter
    ${SRC_DIR}/operations/OtlpExporterAdapter.cpp
  )
  target_include_directories(shorthand_otlp_exporter PRIVATE ${SRC_DIR})
  target_link_libraries(shorthand_otlp_exporter PRIVATE shorthand_runtime)
endif()

# Preserve the frozen C ABI while enabling real inference in installed runtimes.
if(SHORTHAND_HAS_ONNXRUNTIME)
  set(runtime_targets shorthand_runtime shorthand_runtime_shared)
  if(SHORTHAND_BUILD_RUNTIME_PHASE_PROFILE)
    add_library(shorthand_runtime_profiled STATIC EXCLUDE_FROM_ALL ${SHORTHAND_RUNTIME_SOURCES})
    target_compile_features(shorthand_runtime_profiled PUBLIC cxx_std_17)
    target_include_directories(shorthand_runtime_profiled PUBLIC ${SRC_DIR})
    target_link_libraries(shorthand_runtime_profiled PUBLIC Threads::Threads)
    target_compile_definitions(shorthand_runtime_profiled PUBLIC SHORTHAND_RUNTIME_PHASE_PROFILE=1)
    list(APPEND runtime_targets shorthand_runtime_profiled)
  endif()
  foreach(runtime_target IN LISTS runtime_targets)
    target_sources(${runtime_target} PRIVATE ${SHORTHAND_AI_RUNTIME_SOURCES} ${SRC_DIR}/runtime/AIRuntimeBridgeAdapter.cpp
      ${SRC_DIR}/module/Sha256.cpp)
    target_compile_definitions(${runtime_target} PRIVATE SHORTHAND_RUNTIME_ENABLE_AI_RUNTIME_BRIDGE=1
      SHORTHAND_HAS_ONNXRUNTIME=1 SHORTHAND_HAS_TENSORRT=0 SHORTHAND_HAS_OPENVINO=${SHORTHAND_HAS_OPENVINO}
      SHORTHAND_HAS_LIBTORCH=0 SHORTHAND_HAS_LLAMACPP=0 SHORTHAND_HAS_OPENBLAS=0 SHORTHAND_HAS_EIGEN=0)
    target_include_directories(${runtime_target} PRIVATE "${ONNXRUNTIME_ROOT}/include")
    target_link_libraries(${runtime_target} PUBLIC ShortHand::OnnxRuntime)
    if(SHORTHAND_HAS_OPENVINO)
      target_include_directories(${runtime_target} PRIVATE "${OPENVINO_ROOT}/include")
    endif()
  endforeach()
elseif(SHORTHAND_BUILD_RUNTIME_PHASE_PROFILE)
  message(FATAL_ERROR "Runtime phase profiling requires the real ONNX Runtime SDK")
endif()

add_executable(short_hand
  ${SRC_DIR}/main.cpp
  ${PARSER_SRC}
  ${SCANNER_SRC}
  ${SRC_DIR}/ast/AST.cpp
  ${SRC_DIR}/module/ModuleResolver.cpp
  ${SRC_DIR}/module/Sha256.cpp
  ${SRC_DIR}/type_system/ProductionTypeSystem.cpp
  ${SRC_DIR}/enterprise/EnterpriseLanguage.cpp
  ${SRC_DIR}/visitors/AST_Printer.cpp
  ${SRC_DIR}/visitors/Interpreter.cpp
  ${SRC_DIR}/visitors/IR_Generator.cpp
  ${SRC_DIR}/visitors/IR_Generator_Module.cpp
  ${SRC_DIR}/visitors/SemanticAnalyzer.cpp
  ${SRC_DIR}/visitors/Diagnostics.cpp
  ${SRC_DIR}/evidence/EvidenceEmitter.cpp
  ${SRC_DIR}/runtime/TensorLoader.cpp
  ${SHORTHAND_AI_RUNTIME_SOURCES}
)
if(TARGET shorthand_runtime_source_lowering)
  add_dependencies(short_hand shorthand_runtime_source_lowering)
endif()
target_include_directories(short_hand PRIVATE ${SRC_DIR} ${GENERATED_DIR})
target_compile_options(short_hand PRIVATE ${LLVM_CXXFLAGS})
target_compile_definitions(short_hand PRIVATE SHORTHAND_HAS_ONNXRUNTIME=${SHORTHAND_HAS_ONNXRUNTIME} SHORTHAND_HAS_TENSORRT=${SHORTHAND_HAS_TENSORRT} SHORTHAND_HAS_OPENVINO=${SHORTHAND_HAS_OPENVINO} SHORTHAND_HAS_LIBTORCH=${SHORTHAND_HAS_LIBTORCH} SHORTHAND_HAS_LLAMACPP=${SHORTHAND_HAS_LLAMACPP} SHORTHAND_HAS_OPENBLAS=${SHORTHAND_HAS_OPENBLAS} SHORTHAND_HAS_EIGEN=${SHORTHAND_HAS_EIGEN})
if(SHORTHAND_HAS_ONNXRUNTIME)
  target_include_directories(short_hand PRIVATE ${ONNXRUNTIME_ROOT}/include)
  target_link_libraries(short_hand PRIVATE ShortHand::OnnxRuntime)
  # llvm-config commonly contributes -fno-exceptions. The ONNX Runtime C++ API
  # throws Ort::Exception, and ShortHand deliberately catches it to return a
  # recoverable inference result instead of terminating the process.
  if(MSVC)
    target_compile_options(short_hand PRIVATE /EHsc)
  else()
    target_compile_options(short_hand PRIVATE -fexceptions)
  endif()
endif()
target_link_libraries(short_hand PRIVATE ${LLVM_LDFLAGS})

find_library(FL_LIBRARY fl)
if(FLEX_LIBRARIES)
  target_link_libraries(short_hand PRIVATE ${FLEX_LIBRARIES})
elseif(FL_LIBRARY)
  target_link_libraries(short_hand PRIVATE ${FL_LIBRARY})
endif()

# The language server is a first-class native tool. Keeping it dependency-light
# means every existing CMake platform lane compiles it even when optional AI
# backends are absent. Protocol qualification remains in the dedicated tooling
# gate, while normal install consumers receive the executable in bin/.
add_executable(shorthand_lsp
  ${SRC_DIR}/tooling/LanguageServerMain.cpp
)
target_compile_features(shorthand_lsp PRIVATE cxx_std_17)

add_executable(green_ai_tool ${SRC_DIR}/green_ai/GreenAITool.cpp)

add_executable(shorthand_c3eco_measure
  ${SRC_DIR}/evidence/MeasurementWorkbook.cpp
)
target_compile_features(shorthand_c3eco_measure PRIVATE cxx_std_17)

add_executable(shorthand_c3eco_lifecycle_boundary
  ${SRC_DIR}/evidence/LifecycleCloudBoundary.cpp
)
target_compile_features(shorthand_c3eco_lifecycle_boundary PRIVATE cxx_std_17)

add_executable(shorthand_c3eco_assess
  ${SRC_DIR}/evidence/CertificationAssessment.cpp
  ${SRC_DIR}/evidence/C3EcoAssessmentScoring.cpp
)
target_compile_features(shorthand_c3eco_assess PRIVATE cxx_std_17)

add_executable(shorthand_c3eco_audit
  ${SRC_DIR}/evidence/AuditorBundle.cpp
  ${SRC_DIR}/evidence/CertificationAssessment.cpp
  ${SRC_DIR}/evidence/C3EcoAssessmentScoring.cpp
  ${SRC_DIR}/module/Sha256.cpp
)
target_compile_features(shorthand_c3eco_audit PRIVATE cxx_std_17)
target_compile_definitions(shorthand_c3eco_audit PRIVATE SHORTHAND_C3ECO_ASSESS_LIBRARY)
target_link_libraries(shorthand_c3eco_audit PRIVATE OpenSSL::Crypto)

# Additive CPU qualification tool; the compiler syntax and runtime ABI are unchanged.
add_executable(shorthand_ai_qualify
  ${SRC_DIR}/ai_runtime/QualificationMain.cpp
  ${SRC_DIR}/ai_runtime/Qualification.cpp
  ${SRC_DIR}/ai_runtime/ApplicationQualification.cpp
  ${SRC_DIR}/serving/ServingRuntime.cpp
  ${SRC_DIR}/ai_runtime/OnnxArtifact.cpp
  ${SRC_DIR}/ai_runtime/ExecutionPlan.cpp
  ${SRC_DIR}/ai_runtime/energy/EnergyMeasurement.cpp
  ${SRC_DIR}/ai_runtime/energy/PowercapEnergyCollector.cpp
  ${SRC_DIR}/ai_runtime/energy/ExternalMeterCollector.cpp
  ${SRC_DIR}/ai_runtime/energy/NvmlEnergyCollector.cpp
  ${SRC_DIR}/ai_runtime/training/TrainingQualification.cpp
  ${SHORTHAND_AI_RUNTIME_SOURCES}
  ${SRC_DIR}/module/Sha256.cpp
  ${SRC_DIR}/evidence/CertificationAssessment.cpp
  ${SRC_DIR}/evidence/C3EcoAssessmentScoring.cpp
)
execute_process(COMMAND git rev-parse HEAD WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  OUTPUT_VARIABLE SHORTHAND_QUALIFICATION_REVISION OUTPUT_STRIP_TRAILING_WHITESPACE)
target_compile_features(shorthand_ai_qualify PRIVATE cxx_std_17)
target_compile_definitions(shorthand_ai_qualify PRIVATE SHORTHAND_C3ECO_ASSESS_LIBRARY
  SHORTHAND_HAS_ONNXRUNTIME=${SHORTHAND_HAS_ONNXRUNTIME}
  SHORTHAND_HAS_OPENVINO=${SHORTHAND_HAS_OPENVINO}
  SHORTHAND_QUALIFICATION_REVISION="${SHORTHAND_QUALIFICATION_REVISION}")
target_link_libraries(shorthand_ai_qualify PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
if(SHORTHAND_HAS_ONNXRUNTIME)
  target_include_directories(shorthand_ai_qualify PRIVATE ${ONNXRUNTIME_ROOT}/include)
  target_link_libraries(shorthand_ai_qualify PRIVATE ShortHand::OnnxRuntime)
endif()
if(WIN32 AND SHORTHAND_HAS_ONNXRUNTIME AND ort_runtime_files)
  # Windows loads System32\onnxruntime.dll before PATH; deploy the pinned SDK
  # DLLs beside build-tree executables so they always bind the pinned SDK.
  set(_shorthand_ort_build_dir "${CMAKE_CURRENT_BINARY_DIR}")
  if(CMAKE_CONFIGURATION_TYPES)
    set(_shorthand_ort_build_dir "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
  endif()
  add_custom_target(shorthand_copy_ort_dlls
    COMMAND ${CMAKE_COMMAND} -E make_directory "${_shorthand_ort_build_dir}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ort_runtime_files} "${_shorthand_ort_build_dir}"
    COMMENT "Copying ONNX Runtime DLLs into build directory"
  )
  add_dependencies(short_hand shorthand_copy_ort_dlls)
  add_dependencies(shorthand_ai_qualify shorthand_copy_ort_dlls)
endif()
if(SHORTHAND_HAS_OPENVINO)
  target_include_directories(shorthand_ai_qualify PRIVATE ${OPENVINO_ROOT}/include)
endif()


if(SHORTHAND_HAS_ONNXRUNTIME)
  message(STATUS "ONNX Runtime root: ${ONNXRUNTIME_ROOT}")
elseif(DEFINED ENV{ONNXRUNTIME_ROOT})
  message(STATUS "ONNX Runtime root: $ENV{ONNXRUNTIME_ROOT}")
else()
  message(STATUS "ONNXRUNTIME_ROOT not set; optional AI runtime integration is not built by CMake")
endif()

if(DEFINED ENV{LIBTORCH_ROOT})
  message(STATUS "LibTorch root: $ENV{LIBTORCH_ROOT}")
else()
  message(STATUS "LIBTORCH_ROOT not set; optional training demo is not built by CMake")
endif()

install(TARGETS
  shorthand_aot_support
  shorthand_runtime
  shorthand_runtime_shared
  shorthand_ai_bridge
  shorthand_ai_bridge_shared
  shorthand_core
  shorthand_core_shared
  shorthand_serving
  EXPORT ShortHandTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand
)

install(TARGETS short_hand green_ai_tool shorthand_lsp shorthand_serving_worker shorthand_c3eco_measure shorthand_c3eco_lifecycle_boundary shorthand_c3eco_assess shorthand_c3eco_audit shorthand_ai_qualify
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY schemas/c3eco/
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/schemas/c3eco
  FILES_MATCHING PATTERN "*.schema.json"
)
install(FILES schemas/ai_cpu_qualification_config_v1.schema.json schemas/ai_application_config_v1.schema.json schemas/ai_comparison_policy_v1.schema.json schemas/c3eco_lifecycle_cloud_boundary_v1.schema.json
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/schemas
)
install(FILES docs/ai_cpu_energy_qualification.md docs/ai_application_qualification.md docs/ai_comparison_measurement.md docs/c3eco_lifecycle_cloud_boundary.md
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/docs
)
install(FILES docs/c3eco_auditor_bundle.md docs/c3eco_independent_pilot.md
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/docs
)
install(FILES docs/cpu_release_packages.md
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/docs
)
install(FILES scripts/release_closeout.py
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/tools
)
install(FILES docs/release_claims_closeout.md docs/release_closeout_ledger.json
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/docs
)
install(FILES schemas/release/release_closeout_v1.schema.json schemas/release/release_closeout_ledger_v1.schema.json
  DESTINATION ${CMAKE_INSTALL_DATADIR}/shorthand/schemas/release
)


if(TARGET shorthand_prometheus_adapter)
  install(TARGETS shorthand_prometheus_adapter
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  )
endif()

if(TARGET shorthand_otlp_exporter)
  install(TARGETS shorthand_otlp_exporter
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  )
endif()

install(FILES ${SRC_DIR}/aot/AotSupport.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand/aot)

install(FILES
  ${SRC_DIR}/runtime/ShorthandRuntime.h
  ${SRC_DIR}/runtime/AIRuntimeBridgeAdapter.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand/runtime
)
install(FILES
  ${SRC_DIR}/core/ShorthandCore.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand/core
)
install(FILES
  ${SRC_DIR}/serving/ServingRuntime.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand/serving
)
install(FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/abi/shorthand_core_ffi_v1.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand/abi
)
install(FILES
  ${SRC_DIR}/ai_runtime/AI_Types.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand/ai_runtime
)
install(FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/abi/shorthand_runtime_abi_v1.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/shorthand/abi
)

set(SHORTHAND_INSTALL_CMAKEDIR ${CMAKE_INSTALL_LIBDIR}/cmake/ShortHand)
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ShortHandConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/ShortHandConfig.cmake
  INSTALL_DESTINATION ${SHORTHAND_INSTALL_CMAKEDIR}
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/ShortHandConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/shorthand-runtime.pc.in
  ${CMAKE_CURRENT_BINARY_DIR}/shorthand-runtime.pc
  @ONLY
)
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/shorthand-core.pc.in
  ${CMAKE_CURRENT_BINARY_DIR}/shorthand-core.pc
  @ONLY
)
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/shorthand-ai-bridge.pc.in
  ${CMAKE_CURRENT_BINARY_DIR}/shorthand-ai-bridge.pc
  @ONLY
)

install(EXPORT ShortHandTargets
  FILE ShortHandTargets.cmake
  NAMESPACE ShortHand::
  DESTINATION ${SHORTHAND_INSTALL_CMAKEDIR}
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/ShortHandConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/ShortHandConfigVersion.cmake
  DESTINATION ${SHORTHAND_INSTALL_CMAKEDIR}
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/shorthand-runtime.pc
  ${CMAKE_CURRENT_BINARY_DIR}/shorthand-ai-bridge.pc
  ${CMAKE_CURRENT_BINARY_DIR}/shorthand-core.pc
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)

if(SHORTHAND_BUILD_MLIR)
  add_subdirectory(mlir)
  target_sources(short_hand PRIVATE ${SRC_DIR}/semantic_ir/SemanticIRBuilder.cpp ${SRC_DIR}/enterprise/EnterpriseValues.cpp
    ${SRC_DIR}/aot/PrepareAot.cpp ${SRC_DIR}/aot/StaticAffineModel.cpp)
  # Native import catches malformed input even in SDKs without ORT.
  if(MSVC)
    target_compile_options(short_hand PRIVATE /EHsc)
  else()
    target_compile_options(short_hand PRIVATE -fexceptions)
  endif()
  target_link_libraries(short_hand PRIVATE ShortHandMLIRLowering)
  target_compile_definitions(short_hand PRIVATE SHORTHAND_HAS_MLIR=1)
endif()

if(SHORTHAND_BUILD_TESTING)
  enable_testing()
  if(BASH_EXECUTABLE)
    add_test(NAME mlir_dialect
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_mlir_dialect.sh)
  set_tests_properties(mlir_dialect PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} TIMEOUT 1800)

  add_test(
    NAME production_truth_traceability
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_production_truth.sh
  )
  set_tests_properties(production_truth_traceability PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>;SHORTHAND_C3ECO_MEASURE_BIN=$<TARGET_FILE:shorthand_c3eco_measure>;SHORTHAND_C3ECO_ASSESS_BIN=$<TARGET_FILE:shorthand_c3eco_assess>;SHORTHAND_C3ECO_AUDIT_BIN=$<TARGET_FILE:shorthand_c3eco_audit>"
  )

  add_test(
    NAME production_truth_negative
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/governance/test_production_truth_negative.sh
  )
  set_tests_properties(production_truth_negative PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

  add_test(
    NAME production_type_memory_model
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_production_type_memory_model.sh
  )
  set_tests_properties(production_type_memory_model PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

  add_test(
    NAME functions_control_error_semantics
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_functions_control_error_semantics.sh
  )

  add_test(
    NAME enterprise_packages_stdlib_ffi
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_enterprise_packages_stdlib_ffi.sh
  )
  set_tests_properties(enterprise_packages_stdlib_ffi PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>"
  )

  add_test(
    NAME concurrent_serving_runtime
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_concurrent_serving_runtime.sh
  )
  set_tests_properties(concurrent_serving_runtime PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  )
  set_tests_properties(functions_control_error_semantics PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>;SHORTHAND_RUNTIME_LIB=$<TARGET_FILE:shorthand_runtime>"
  )

  add_test(
    NAME green_ai_tool_tests
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/green_ai/test_green_ai_tool.sh
  )
  set_tests_properties(green_ai_tool_tests PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_GREEN_AI_TOOL_BIN=$<TARGET_FILE:green_ai_tool>"
  )

  add_test(
    NAME c3eco_language_blocks
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_c3eco_language_blocks.sh
  )
  set_tests_properties(c3eco_language_blocks PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>"
  )

  add_test(
    NAME c3eco_certification_profile
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_c3eco_certification_profile.sh
  )
  set_tests_properties(c3eco_certification_profile PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>"
  )

  add_test(
    NAME c3eco_measurement_workbook
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_c3eco_measurement_workbook.sh
  )
  set_tests_properties(c3eco_measurement_workbook PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_C3ECO_MEASURE_BIN=$<TARGET_FILE:shorthand_c3eco_measure>"
  )

  add_test(
    NAME c3eco_lifecycle_cloud_boundary
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_c3eco_lifecycle_cloud_boundary.sh
  )
  set_tests_properties(c3eco_lifecycle_cloud_boundary PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  )

  add_test(
    NAME c3eco_certification_assessment
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_c3eco_assessment.sh
  )
  set_tests_properties(c3eco_certification_assessment PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>;SHORTHAND_C3ECO_MEASURE_BIN=$<TARGET_FILE:shorthand_c3eco_measure>;SHORTHAND_C3ECO_ASSESS_BIN=$<TARGET_FILE:shorthand_c3eco_assess>"
  )

  add_test(
    NAME c3eco_auditor_bundle
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_c3eco_auditor_bundle.sh
  )

  add_test(NAME ai_cpu_energy_qualification
    COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_ai_energy_qualification.sh)
  set(_shorthand_ai_energy_env
    "SHORTHAND_AI_QUALIFY_BIN=$<TARGET_FILE:shorthand_ai_qualify>"
    "SHORTHAND_C3ECO_MEASURE_BIN=$<TARGET_FILE:shorthand_c3eco_measure>"
    "SHORTHAND_AI_ENERGY_REQUIRE_ONNX=${SHORTHAND_HAS_ONNXRUNTIME}"
  )
  if(SHORTHAND_HAS_ONNXRUNTIME)
    list(APPEND _shorthand_ai_energy_env "ONNXRUNTIME_ROOT=${ONNXRUNTIME_ROOT}")
  endif()
  set_tests_properties(ai_cpu_energy_qualification PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "${_shorthand_ai_energy_env}")
  set_tests_properties(c3eco_auditor_bundle PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>;SHORTHAND_C3ECO_MEASURE_BIN=$<TARGET_FILE:shorthand_c3eco_measure>;SHORTHAND_C3ECO_AUDIT_BIN=$<TARGET_FILE:shorthand_c3eco_audit>"
  )
  endif()

  add_test(
    NAME cmake_short_hand_greenai_run
    COMMAND $<TARGET_FILE:short_hand> ${CMAKE_CURRENT_SOURCE_DIR}/Compiler_new_ws/Short_Hand/examples/greenai_report.short run
  )
  set_tests_properties(cmake_short_hand_greenai_run PROPERTIES
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    PASS_REGULAR_EXPRESSION "GreenAI workload"
  )

  add_test(
    NAME cmake_shorthand_runtime_builds
    COMMAND ${CMAKE_COMMAND} -E echo "$<TARGET_FILE:shorthand_runtime>"
  )

  add_test(
    NAME cmake_shorthand_lsp_builds
    COMMAND ${CMAKE_COMMAND} -E echo "$<TARGET_FILE:shorthand_lsp>"
  )

  add_test(
    NAME cmake_shorthand_c3eco_measure_builds
    COMMAND ${CMAKE_COMMAND} -E echo "$<TARGET_FILE:shorthand_c3eco_measure>"
  )

  add_test(
    NAME cmake_shorthand_c3eco_assess_builds
    COMMAND ${CMAKE_COMMAND} -E echo "$<TARGET_FILE:shorthand_c3eco_assess>"
  )

  if(BASH_EXECUTABLE)
    add_test(
      NAME language_comprehensive
      COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/language_comprehensive/run_comprehensive_suite.sh
    )
    set_tests_properties(language_comprehensive PROPERTIES
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
      ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>;SHORTHAND_RUNTIME_LIB=$<TARGET_FILE:shorthand_runtime>"
    )

    add_test(
      NAME target_isa_and_metadata
      COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/language_comprehensive/test_target_isa_and_metadata.sh
    )
    set_tests_properties(target_isa_and_metadata PROPERTIES
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
      ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>;SHORTHAND_RUNTIME_LIB=$<TARGET_FILE:shorthand_runtime>"
    )
  endif()

  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(
      NAME language_differential_fuzzer
      COMMAND ${Python3_EXECUTABLE} -m unittest ${CMAKE_CURRENT_SOURCE_DIR}/tests/language_comprehensive/test_differential_fuzzer.py -v
    )
    set_tests_properties(language_differential_fuzzer PROPERTIES
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
      ENVIRONMENT "SHORTHAND_BIN=$<TARGET_FILE:short_hand>;SHORTHAND_RUNTIME_LIB=$<TARGET_FILE:shorthand_runtime>"
    )

    if(SHORTHAND_HAS_ONNXRUNTIME)
      add_test(
        NAME large_tensors_and_bulk_loader
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/test_large_tensors_and_bulk_loader.py
                ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR} ${ONNXRUNTIME_ROOT}
      )
    else()
      add_test(
        NAME large_tensors_and_bulk_loader
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/integration/test_large_tensors_and_bulk_loader.py
                ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR}
      )
    endif()
    set_tests_properties(large_tensors_and_bulk_loader PROPERTIES
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
  endif()

  if(SHORTHAND_HAS_ONNXRUNTIME)
    add_executable(test_onnx_dynamic_shapes
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/ai_runtime/test_onnx_dynamic_shapes.cpp
      ${SHORTHAND_AI_RUNTIME_SOURCES}
    )
    target_compile_features(test_onnx_dynamic_shapes PRIVATE cxx_std_17)
    target_include_directories(test_onnx_dynamic_shapes PRIVATE ${SRC_DIR} ${ONNXRUNTIME_ROOT}/include)
    target_compile_definitions(test_onnx_dynamic_shapes PRIVATE SHORTHAND_HAS_ONNXRUNTIME=${SHORTHAND_HAS_ONNXRUNTIME})
    target_link_libraries(test_onnx_dynamic_shapes PRIVATE shorthand_runtime ShortHand::OnnxRuntime Threads::Threads)
    add_test(
      NAME onnx_dynamic_shapes
      COMMAND $<TARGET_FILE:test_onnx_dynamic_shapes>
    )
    if(WIN32)
      file(TO_NATIVE_PATH "${ONNXRUNTIME_ROOT}/lib" _shorthand_ort_lib_native)
      string(REPLACE ";" "\\;" _shorthand_escaped_path "$ENV{PATH}")
      set(_shorthand_ort_test_env "PATH=${_shorthand_ort_lib_native}\\;${_shorthand_escaped_path}")
    elseif(APPLE)
      set(_shorthand_ort_test_env "DYLD_LIBRARY_PATH=${ONNXRUNTIME_ROOT}/lib:$ENV{DYLD_LIBRARY_PATH}")
    else()
      set(_shorthand_ort_test_env "LD_LIBRARY_PATH=${ONNXRUNTIME_ROOT}/lib:$ENV{LD_LIBRARY_PATH}")
    endif()
    set_tests_properties(onnx_dynamic_shapes PROPERTIES
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
      ENVIRONMENT "${_shorthand_ort_test_env}"
    )
  endif()

  if(BASH_EXECUTABLE)
    add_test(
      NAME runtime_production_packaging
      COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_runtime_production_packaging.sh
    )
    set_tests_properties(runtime_production_packaging PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

    if(TARGET shorthand_prometheus_adapter)
      add_test(
        NAME prometheus_scrape_adapter
        COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_prometheus_scrape_adapter.sh
      )
      set_tests_properties(prometheus_scrape_adapter PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endif()

    if(TARGET shorthand_otlp_exporter)
      add_test(
        NAME otlp_exporter_adapter
        COMMAND ${BASH_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_otlp_exporter_adapter.sh
      )
      set_tests_properties(otlp_exporter_adapter PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endif()
  endif()
endif()
