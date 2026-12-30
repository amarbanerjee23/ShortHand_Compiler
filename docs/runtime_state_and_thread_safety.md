# ShortHand runtime state and thread-safety contract

runtime_state_contract_version: 1.0.0
runtime_state_model: single_process_wide_default_context
runtime_thread_safety_status: serialized_public_abi
runtime_multi_tenant_isolation: process_boundary_required
production_claim_boundary: thread_safe_does_not_mean_multi_tenant_isolated

## Purpose

The runtime ABI v1 exposes a fixed set of process-level C functions. PR #60 defines how those functions behave when multiple threads call them concurrently without changing the frozen ABI v1 symbol set.

## State model

Runtime ABI v1 owns one process-wide default context containing:

- model registrations,
- tensor registrations,
- Green AI contracts,
- Green AI measurements,
- inference counters,
- last-inference status, backend, reason, telemetry and bridge evidence,
- generated observability, Prometheus and OTLP-like snapshots.

The context is intentionally shared by all threads in the process. It is not a tenant, request or session isolation boundary.

## Synchronization contract

The packaged `libshorthand_runtime.a` and CMake `shorthand_runtime` target expose the original 25 ABI v1 symbols through `RuntimeThreadSafeFacade.cpp` and `ShorthandRuntime.cpp`.

The runtime uses dedicated lock domains rather than one process-wide recursive mutex:

1. **Atomic counters**: model, tensor, contract, measurement, and inference counters use `std::atomic<int>` so counter getters read without blocking on inference.
2. **Registry metadata (`std::shared_mutex`)**: registrations and `short_runtime_reset()` acquire an exclusive lock, while `short_ai_infer` and `short_ai_infer_f32` acquire a brief shared lock to snapshot metadata before releasing it.
3. **Prepared session cache and immutable slot (`std::mutex` + `std::shared_ptr`)**: session handles are snapshotted under short-lived mutexes so ONNX Runtime CPU inference and `immutable_v1::bind` preparation run outside locks with per-thread scratch buffers bounded to 65536 floats.
4. **Telemetry metadata (`std::mutex`)**: `last_infer_*` and bridge request state are guarded by a dedicated short-lived telemetry mutex, while JSON/Prometheus/OTLP formatting runs outside locks into thread-local snapshot storage.

A strict lock hierarchy (`registry_mutex` before `cache_mutex` or `telemetry_mutex`) prevents lock-order inversions and deadlocks.

## String-returning functions

Each string-returning function snapshots the relevant metadata under the short-lived telemetry mutex and formats the returned string into per-function thread-local snapshot storage outside locks.

For each string-returning function, the returned pointer:

- belongs to the calling thread,
- remains valid until the same function is called again on that thread or the thread exits,
- is not invalidated by another thread changing runtime state,
- must not be freed by the caller.

Callers should copy the value when it must outlive the next call on the same thread.

## Reset and lifecycle

`short_runtime_reset()` is an exclusive serialized operation. When it returns:

- all process-wide registrations and measurements are cleared,
- all inference counters are zero,
- last-inference state returns to the documented initial values,
- future calls observe the reset state.

A reset may run concurrently with other public calls, but the mutex defines a total order. It does not cancel an operation that already holds the runtime lock.

## Isolation boundary

ABI v1 does not expose context handles. Therefore:

- independent tenants must use separate processes,
- independent tests should call `short_runtime_reset()` before and after use,
- one thread cannot create a private registry invisible to another thread,
- a future handle-based context API would require an additive API design and separate versioned evidence.

This tested explicit limitation satisfies the current enterprise requirement without silently changing the frozen ABI.

## Compatibility design

`ShorthandRuntime.cpp` is compiled under private `shimpl_*` names only for the packaged runtime library. `RuntimeThreadSafeFacade.cpp` owns the frozen 25 public `short_*` symbols.

The private symbols are implementation details and are not part of ABI v1. Direct source-level test harnesses that compile `ShorthandRuntime.cpp` continue to work as before, while distributed runtime artifacts use the synchronized façade.

## CI evidence

- `tests/runtime/test_runtime_state_thread_safety.sh`
- `scripts/check_runtime_state_thread_safety.sh`
- `abi/runtime_public_symbols_v1.txt`
- `scripts/check_runtime_abi_api_stability.sh`

The test validates:

1. concurrent model, tensor, contract and measurement registration,
2. exact final counts after concurrent operations,
3. concurrent no-execution inference attempts with honest counters,
4. concurrent JSON, Prometheus and OTLP-like snapshot reads,
5. thread-local string snapshot stability while another thread changes last-inference state,
6. reset ordering and zero-state recovery,
7. unchanged ABI v1 public symbol count.

## Claim boundary

Passing this gate means the existing process-wide ABI is data-race protected and behaviorally serialized for calls made through the packaged runtime library.

It does not mean:

- tenant-level state isolation exists,
- backend inference executes in parallel,
- lock-free progress is guaranteed,
- cross-process shared state exists,
- the language is production-ready by itself.
