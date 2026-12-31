# Known Limitations

known_limitations_version: 2026-09-18-pr102
current_maturity: controlled_beta
production_claim: false
production_backend_scope: linux-x64-cpu-v1

The active beta-0.7 contract retains beta-0.5 cross-mode execution for exact scalars, fixed numeric/boolean arrays, functions, recursion, lexical locals, structured loops/returns and same-block label transfers, and now unifies bounded composite types (`record`, `enum`, `option`, `result`, numeric `slice`) and alias-qualified module member access/calls (`alias.symbol`, `alias.fn(...)`, `alias.arr[i]`) across the interpreter, LLVM IR, and MLIR backends with deterministic module-scoped symbol mangling. Legacy `enterprise-check` (`shorthand.enterprise_language.v1`) and standalone `shorthand.enterprise_language.v2` value mode remain available as deprecated compatibility surfaces (`SHD9001`). Beta-0.7 adds typed C3-ECO preparation metadata; PR89/PR90 add measurement and candidate assessment tools, not certification. Nested composites, arrays of composites, owned string arrays, by-value composite FFI, nested package dependencies and a network registry remain unavailable. Package v2 is deliberately offline and the core library is bounded to its 1.0.0 C ABI. Representative AI quality baselines, measured performance/energy and the additional audit closeout evidence remain open. PR99 adds an executable pilot/RC aggregate, but its decision remains blocked by retained evidence.

ONNX Runtime CPU is mandatory live numerical evidence for the declared `linux-x64-cpu-v1` production backend scope on the inherited Linux x64 CI lane. TensorRT, OpenVINO, LibTorch, llama.cpp, GPU, TPU and NPU paths remain experimental or inventory-only. Their absent SDKs or devices are never counted as production execution evidence.

## AI runtime abstraction limitations

Fallback is always available for deterministic negative behavior but never claims successful inference; it reports `not_executed` with `backend_not_available`. A locally installed SDK or detected accelerator does not imply qualification. The only qualified v1 pair is ONNX Runtime CPU on Linux x64 CPU.

The `shorthand.serving.runtime.v1` scheduler provides process-scoped tenant isolation, bounded concurrency/admission, deadlines, cooperative cancellation, health, low-cardinality metrics and graceful drain. It intentionally has no public listener. Authentication, authorization, TLS, cross-tenant multiplexing and hard termination of a handler that ignores the cancellation token require an external host/process boundary and are not qualified. The legacy default runtime context and loopback metrics adapter remain separate and are not hardened public ingress. The signed-release workflow remains partial until a real protected tag publication produces cryptographically verified attestations.

C3-ECO outputs are candidate evidence only. A conformant `shorthand.c3eco.profile.v2` plus `shorthand.c3eco.measurement_workbook.v1` can feed `shorthand.c3eco.assessment.v1`, but the resulting level is only a recommendation for external review. ShortHand is not officially certified, cannot publish a certification level from this tool, and does not claim that a language, runtime, cloud or model is inherently green. Energy, carbon or electricity-cost claims require a declared functional unit/boundary, real measurement or transparent estimation, provenance, uncertainty and quality equivalence.

Historical limitations marker: known_limitations_version: 2026-09-01-pr88.

PR91 implements `shorthand.c3eco.auditor_bundle.v1`: signed artifact/reference lineage, native assessment replay, retention-policy and surveillance verification, nonconformity handling, redacted public reports and separate estimated readiness. See [the auditor contract](c3eco_auditor_bundle.md). It does not grant certification or independently verify storage retention.

PR92 implements the generated MLIR dialect and downstream SDK for Linux x64/LLVM 18. GitHub PR94 adds executable source/SDK lowering in that scope. Nested or heap-owning composites, composite FFI, escaping stack borrows and other MLIR platforms remain unsupported; see [the exact v2 surface](mlir_lowering.md).

PR96 qualifies a bounded real optical-digit application and native/Python execution comparison. Broader model families, independently calibrated paired energy, performance budgets and enterprise pilot evidence remain open. See [application boundaries](ai_application_qualification.md).

PR97 implements [measurement replay and regression controls](ai_comparison_measurement.md). PR99 adds [the enterprise pilot and release-candidate contract](enterprise_pilot_release_candidate.md), including isolated SDK lifecycle, rollback and blocker aggregation. The mandatory native gate adds synthetic replay/negative cases, and the real locked Python gate assesses its execution bundle. Calibrated physical observations, broader workload baselines and protected release evidence remain open.

Historical limitations marker: known_limitations_version: 2026-09-15-pr97.

PR101 implements [independent reproduction and draft-standard pilot verification](c3eco_independent_pilot.md) over signed PR91 bundles. Candidate consistency receipts do not authenticate physical measurements, legal independence, actual storage retention or certification. G8/S9/S12 and TST017/TST025/TST026 remain partial; PR102 is the active final planned implementation batch.

PR102 adds [release claims and audit closeout](release_claims_closeout.md). Its 25-finding ledger retains 13 evidence-pending findings; public capabilities and live release identity are checked without granting GA authority. Physical/quality/organizational/protected-release evidence remains mandatory after the implementation sequence.
