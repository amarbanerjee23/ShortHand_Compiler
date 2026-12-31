#include "serving/ServingRuntime.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace shorthand::serving;
using namespace std::chrono_literals;

namespace {

[[noreturn]] void fail(const std::string &message) {
    std::cerr << "FAIL serving runtime unit: " << message << '\n';
    std::exit(1);
}

void require(bool condition, const std::string &message) {
    if (!condition) fail(message);
}

RuntimeLimits limitsFor(const std::string &tenant) {
    RuntimeLimits limits;
    limits.tenant_scope = tenant;
    limits.worker_threads = 1;
    limits.queue_capacity = 2;
    limits.max_in_flight = 3;
    limits.completed_result_capacity = 8;
    limits.max_request_bytes = 32;
    limits.max_response_bytes = 32;
    limits.max_deadline = 2s;
    return limits;
}

Request request(std::string id, std::string tenant, std::string payload = "value",
                std::chrono::milliseconds timeout = 1s) {
    return Request{std::move(id), std::move(tenant), std::move(payload), timeout};
}

void validationAndIsolation() {
    bool rejected_config = false;
    try {
        RuntimeLimits invalid;
        invalid.tenant_scope = "bad tenant";
        ServingRuntime runtime(invalid, [](const Request &, const CancellationToken &) {
            return HandlerResult::succeeded("unexpected");
        });
    } catch (const std::invalid_argument &) {
        rejected_config = true;
    }
    require(rejected_config, "invalid configuration was accepted");

    rejected_config = false;
    try {
        RuntimeLimits invalid = limitsFor("aggregate");
        invalid.max_in_flight_request_bytes = invalid.max_request_bytes - 1;
        ServingRuntime runtime(invalid, [](const Request &, const CancellationToken &) {
            return HandlerResult::succeeded("unexpected");
        });
    } catch (const std::invalid_argument &) {
        rejected_config = true;
    }
    require(rejected_config, "invalid aggregate byte configuration was accepted");

    rejected_config = false;
    try {
        ServingRuntime runtime(limitsFor("handler"), RequestHandler{});
    } catch (const std::invalid_argument &) {
        rejected_config = true;
    }
    require(rejected_config, "missing handler configuration was accepted");

    ServingRuntime runtime(limitsFor("tenant-a"), [](const Request &value, const CancellationToken &) {
        return HandlerResult::succeeded(value.payload);
    });
    require(runtime.submit(request("cross", "tenant-b")).status ==
                AdmissionStatus::RejectedIsolation,
            "cross-tenant request was admitted");
    require(runtime.submit(request("bad/id", "tenant-a")).status ==
                AdmissionStatus::RejectedInvalid,
            "invalid request identity was admitted");
    require(runtime.submit(request("large", "tenant-a", std::string(33, 'x'))).status ==
                AdmissionStatus::RejectedQuota,
            "oversized request was admitted");
    require(runtime.submit(request("deadline", "tenant-a", "x", 2001ms)).status ==
                AdmissionStatus::RejectedDeadline,
            "out-of-policy deadline was admitted");
    require(runtime.submit(request("ok", "tenant-a")).accepted(), "valid request rejected");
    require(runtime.submit(request("ok", "tenant-a")).status ==
                AdmissionStatus::RejectedDuplicate,
            "duplicate request id was admitted");
    require(runtime.wait("tenant-b", "ok", 1ms).status == LookupStatus::NotFound,
            "cross-tenant result lookup was visible");
    const ResultLookup result = runtime.wait("tenant-a", "ok", 1s);
    require(result.status == LookupStatus::Ready &&
                result.result.status == TerminalStatus::Succeeded && result.result.output == "value",
            "valid request did not complete");
    require(runtime.shutdown(1s), "clean runtime did not drain");
}

void capacityCancellationAndDrain() {
    std::mutex gate_mutex;
    std::condition_variable gate_cv;
    bool first_started = false;
    bool release_first = false;
    ServingRuntime runtime(limitsFor("bounded"), [&](const Request &value,
                                                     const CancellationToken &token) {
        if (value.request_id == "first") {
            std::unique_lock<std::mutex> lock(gate_mutex);
            first_started = true;
            gate_cv.notify_all();
            gate_cv.wait(lock, [&] { return release_first || token.stopRequested(); });
        }
        if (token.stopRequested()) return HandlerResult::failed("cancelled");
        return HandlerResult::succeeded(value.payload);
    });
    require(runtime.submit(request("first", "bounded")).accepted(), "first request rejected");
    {
        std::unique_lock<std::mutex> lock(gate_mutex);
        require(gate_cv.wait_for(lock, 1s, [&] { return first_started; }), "first request did not start");
    }
    require(runtime.submit(request("second", "bounded")).accepted(), "second request rejected");
    require(runtime.submit(request("third", "bounded")).accepted(), "third request rejected");
    const RuntimeHealth saturated = runtime.health();
    require(saturated.live && !saturated.ready && saturated.saturated,
            "saturated runtime remained ready");
    require(runtime.submit(request("fourth", "bounded")).status ==
                AdmissionStatus::RejectedCapacity,
            "queue capacity did not reject saturation");
    require(runtime.cancel("bounded", "second"), "queued cancellation failed");
    const ResultLookup cancelled = runtime.wait("bounded", "second", 1s);
    require(cancelled.status == LookupStatus::Ready &&
                cancelled.result.status == TerminalStatus::Cancelled,
            "queued cancellation produced the wrong terminal status");
    require(runtime.beginDrain(), "drain did not transition the runtime");
    require(runtime.submit(request("after-drain", "bounded")).status ==
                AdmissionStatus::RejectedNotReady,
            "draining runtime accepted new work");
    const RuntimeHealth draining = runtime.health();
    require(draining.live && !draining.ready && draining.draining && !draining.accepting,
            "drain health state is inconsistent");
    {
        std::lock_guard<std::mutex> lock(gate_mutex);
        release_first = true;
    }
    gate_cv.notify_all();
    require(runtime.wait("bounded", "first", 1s).result.status == TerminalStatus::Succeeded,
            "first request did not complete after release");
    require(runtime.wait("bounded", "third", 1s).result.status == TerminalStatus::Succeeded,
            "third request did not complete after release");
    require(runtime.shutdown(1s), "draining runtime did not shut down gracefully");
}

void inFlightQuotaAndRunningCancellation() {
    RuntimeLimits limits = limitsFor("quota");
    limits.queue_capacity = 4;
    limits.max_in_flight = 2;
    limits.max_request_bytes = 4;
    limits.max_in_flight_request_bytes = 8;
    std::mutex gate_mutex;
    std::condition_variable gate_cv;
    bool first_started = false;
    ServingRuntime runtime(limits, [&](const Request &value, const CancellationToken &token) {
        if (value.request_id == "first") {
            std::unique_lock<std::mutex> lock(gate_mutex);
            first_started = true;
            gate_cv.notify_all();
            while (!token.stopRequested()) gate_cv.wait_for(lock, 1ms);
        }
        if (token.stopRequested()) return HandlerResult::failed("cancelled");
        return HandlerResult::succeeded(value.payload);
    });
    require(runtime.submit(request("first", "quota", "1234")).accepted(),
            "first quota request rejected");
    {
        std::unique_lock<std::mutex> lock(gate_mutex);
        require(gate_cv.wait_for(lock, 1s, [&] { return first_started; }),
                "quota handler did not start");
    }
    require(runtime.submit(request("second", "quota", "5678")).accepted(),
            "second quota request rejected");
    require(runtime.submit(request("count-quota", "quota", "x")).status ==
                AdmissionStatus::RejectedQuota,
            "in-flight count quota was not enforced");
    require(runtime.cancel("quota", "first"), "running cancellation failed");
    const ResultLookup cancelled = runtime.wait("quota", "first", 1s);
    require(cancelled.status == LookupStatus::Ready &&
                cancelled.result.status == TerminalStatus::Cancelled,
            "running cancellation produced the wrong terminal status");
    require(runtime.wait("quota", "second", 1s).result.status == TerminalStatus::Succeeded,
            "queued request did not continue after cancellation");

    RuntimeLimits byte_limits = limitsFor("byte-quota");
    byte_limits.queue_capacity = 4;
    byte_limits.max_in_flight = 5;
    byte_limits.max_request_bytes = 4;
    byte_limits.max_in_flight_request_bytes = 4;
    std::mutex byte_mutex;
    std::condition_variable byte_cv;
    bool byte_started = false;
    ServingRuntime byte_runtime(byte_limits,
                                [&](const Request &value, const CancellationToken &token) {
        if (value.request_id == "byte-first") {
            std::unique_lock<std::mutex> lock(byte_mutex);
            byte_started = true;
            byte_cv.notify_all();
            while (!token.stopRequested()) byte_cv.wait_for(lock, 1ms);
        }
        if (token.stopRequested()) return HandlerResult::failed("cancelled");
        return HandlerResult::succeeded(value.payload);
    });
    require(byte_runtime.submit(request("byte-first", "byte-quota", "1234")).accepted(),
            "aggregate byte fixture rejected");
    {
        std::unique_lock<std::mutex> lock(byte_mutex);
        require(byte_cv.wait_for(lock, 1s, [&] { return byte_started; }),
                "aggregate byte handler did not start");
    }
    require(byte_runtime.submit(request("byte-second", "byte-quota", "x")).status ==
                AdmissionStatus::RejectedQuota,
            "aggregate in-flight request byte quota was not enforced");
    require(byte_runtime.cancel("byte-quota", "byte-first"),
            "aggregate byte fixture cancellation failed");
    require(byte_runtime.wait("byte-quota", "byte-first", 1s).result.status ==
                TerminalStatus::Cancelled,
            "aggregate byte fixture did not cancel");
    require(byte_runtime.shutdown(1s), "aggregate byte runtime did not shut down");
    require(runtime.shutdown(1s), "quota runtime did not shut down");
}

void deadlinesFaultsAndResponseQuota() {
    std::mutex gate_mutex;
    std::condition_variable gate_cv;
    bool started = false;
    bool release = false;
    ServingRuntime runtime(limitsFor("faults"), [&](const Request &value,
                                                    const CancellationToken &token) {
        if (value.request_id == "block") {
            std::unique_lock<std::mutex> lock(gate_mutex);
            started = true;
            gate_cv.notify_all();
            gate_cv.wait(lock, [&] { return release || token.stopRequested(); });
        }
        if (value.payload == "throw") throw std::runtime_error("fixture");
        if (value.payload == "fail") return HandlerResult::failed("fixture_failure");
        if (value.payload == "large") return HandlerResult::succeeded(std::string(33, 'r'));
        if (value.payload == "late") {
            std::this_thread::sleep_for(30ms);
            return HandlerResult::succeeded("too-late");
        }
        if (token.stopRequested()) return HandlerResult::failed("stopped");
        return HandlerResult::succeeded(value.payload);
    });
    require(runtime.submit(request("block", "faults", "block", 1s)).accepted(),
            "blocking request rejected");
    {
        std::unique_lock<std::mutex> lock(gate_mutex);
        require(gate_cv.wait_for(lock, 1s, [&] { return started; }), "blocking request did not start");
    }
    require(runtime.submit(request("queued-deadline", "faults", "queued", 20ms)).accepted(),
            "deadline fixture rejected");
    std::this_thread::sleep_for(40ms);
    {
        std::lock_guard<std::mutex> lock(gate_mutex);
        release = true;
    }
    gate_cv.notify_all();
    require(runtime.wait("faults", "block", 1s).result.status == TerminalStatus::Succeeded,
            "blocking fixture failed");
    const ResultLookup expired = runtime.wait("faults", "queued-deadline", 1s);
    require(expired.status == LookupStatus::Ready &&
                expired.result.status == TerminalStatus::DeadlineExceeded,
            "queued deadline was not enforced");

    require(runtime.submit(request("throw", "faults", "throw")).accepted(),
            "throwing handler fixture rejected");
    require(runtime.wait("faults", "throw", 1s).result.status == TerminalStatus::HandlerError,
            "handler exception escaped the serving boundary");
    require(runtime.submit(request("fail", "faults", "fail")).accepted(),
            "failed handler fixture rejected");
    require(runtime.wait("faults", "fail", 1s).result.detail == "fixture_failure",
            "handler failure detail was not deterministic");
    require(runtime.submit(request("response", "faults", "large")).accepted(),
            "response quota fixture rejected");
    const ResultLookup response = runtime.wait("faults", "response", 1s);
    require(response.result.status == TerminalStatus::HandlerError &&
                response.result.detail == "response_quota_exceeded",
            "response byte quota was not enforced");
    require(runtime.submit(request("late", "faults", "late", 10ms)).accepted(),
            "late handler fixture rejected");
    require(runtime.wait("faults", "late", 1s).result.status ==
                TerminalStatus::DeadlineExceeded,
            "late handler success bypassed the deadline");

    const std::string health = runtime.healthJson();
    const std::string metrics = runtime.prometheusMetrics();
    require(health.find("shorthand.serving.health.v1") != std::string::npos,
            "health schema missing");
    require(metrics.find("shorthand_serving_deadline_exceeded_total 2") != std::string::npos,
            "deadline metric missing");
    require(metrics.find("request_id") == std::string::npos &&
                metrics.find("tenant_id") == std::string::npos,
            "high-cardinality or tenant labels leaked into metrics");
    require(runtime.shutdown(1s), "fault runtime did not shut down");
}

void boundedResultRetention() {
    RuntimeLimits limits = limitsFor("retention");
    limits.queue_capacity = 4;
    limits.max_in_flight = 5;
    limits.completed_result_capacity = 2;
    limits.max_response_bytes = 3;
    limits.max_retained_result_bytes = 6;
    ServingRuntime runtime(limits, [](const Request &, const CancellationToken &) {
        return HandlerResult::succeeded("abc");
    });
    require(runtime.submit(request("one", "retention")).accepted(), "retention one rejected");
    require(runtime.submit(request("two", "retention")).accepted(), "retention two rejected");
    require(runtime.submit(request("three", "retention")).accepted(), "retention three rejected");
    const ResultLookup third = runtime.wait("retention", "three", 1s);
    require(third.status == LookupStatus::Ready &&
                third.result.status == TerminalStatus::Succeeded,
            "retention completion did not finish");
    require(runtime.wait("retention", "one", 1ms).status == LookupStatus::NotFound,
            "oldest retained result was not evicted deterministically");
    require(runtime.wait("retention", "two", 1s).status == LookupStatus::Ready,
            "newer retained result was incorrectly evicted");
    const RuntimeMetrics metrics = runtime.metrics();
    require(metrics.result_evictions == 1 && metrics.retained_results == 0 &&
                metrics.retained_result_bytes == 0 && metrics.in_flight_request_bytes == 0,
            "result retention count or byte accounting is inconsistent");
    require(runtime.shutdown(1s), "retention runtime did not shut down");
}

void forcedShutdownAndRestart() {
    std::atomic<bool> started{false};
    ServingRuntime first(limitsFor("restart"), [&](const Request &, const CancellationToken &token) {
        started.store(true, std::memory_order_release);
        while (!token.stopRequested()) std::this_thread::sleep_for(1ms);
        return HandlerResult::failed("stopped");
    });
    require(first.submit(request("long", "restart", "x", 1500ms)).accepted(),
            "long request rejected");
    for (int i = 0; i < 100 && !started.load(std::memory_order_acquire); ++i)
        std::this_thread::sleep_for(2ms);
    require(started.load(std::memory_order_acquire), "long handler did not start");
    require(!first.shutdown(5ms), "forced shutdown was misreported as graceful");
    const ResultLookup stopped = first.wait("restart", "long", 1s);
    require(stopped.status == LookupStatus::Ready &&
                stopped.result.status == TerminalStatus::Cancelled,
            "forced shutdown did not cancel running work");

    ServingRuntime second(limitsFor("restart"), [](const Request &value, const CancellationToken &) {
        return HandlerResult::succeeded(value.payload);
    });
    require(second.submit(request("after-restart", "restart", "recovered")).accepted(),
            "replacement runtime rejected work");
    require(second.wait("restart", "after-restart", 1s).result.output == "recovered",
            "replacement runtime did not execute work");
    require(second.shutdown(1s), "replacement runtime did not shut down");
}

void destructorCancellation() {
    std::atomic<bool> started{false};
    std::atomic<bool> stopped{false};
    {
        ServingRuntime runtime(limitsFor("destructor"),
                               [&](const Request &, const CancellationToken &token) {
            started.store(true, std::memory_order_release);
            while (!token.stopRequested()) std::this_thread::sleep_for(1ms);
            stopped.store(true, std::memory_order_release);
            return HandlerResult::failed("stopped");
        });
        require(runtime.submit(request("implicit", "destructor")).accepted(),
                "destructor fixture rejected");
        for (int i = 0; i < 100 && !started.load(std::memory_order_acquire); ++i)
            std::this_thread::sleep_for(2ms);
        require(started.load(std::memory_order_acquire), "destructor handler did not start");
    }
    require(stopped.load(std::memory_order_acquire),
            "runtime destructor did not cancel and join running work");
}

void mixedDeadlinesCancellationEvictionAndConcurrentWait() {
    // Part A & B: Mixed short/long deadlines under queue backlog + O(1) queued cancellation
    {
        RuntimeLimits limits = limitsFor("indexed");
        limits.worker_threads = 1;
        limits.queue_capacity = 8;
        limits.max_in_flight = 9;
        limits.completed_result_capacity = 32;
        limits.max_request_bytes = 16;
        limits.max_response_bytes = 16;
        limits.max_in_flight_request_bytes = 80;
        limits.max_retained_result_bytes = 512;
        limits.max_deadline = 5s;

        std::mutex gate_mutex;
        std::condition_variable gate_cv;
        bool blocker_started = false;
        bool release_blocker = false;
        ServingRuntime runtime(limits, [&](const Request &value, const CancellationToken &token) {
            if (value.request_id == "blocker") {
                std::unique_lock<std::mutex> lock(gate_mutex);
                blocker_started = true;
                gate_cv.notify_all();
                gate_cv.wait(lock, [&] { return release_blocker || token.stopRequested(); });
            }
            if (token.stopRequested())
                return HandlerResult::failed("cancelled");
            return HandlerResult::succeeded(value.payload);
        });

        require(runtime.submit(request("blocker", "indexed", "12345678", 3s)).accepted(),
                "blocker request rejected");
        {
            std::unique_lock<std::mutex> lock(gate_mutex);
            require(gate_cv.wait_for(lock, 1s, [&] { return blocker_started; }),
                    "blocker did not start");
        }

        // Fill all 8 queue slots with interleaved long and out-of-order short deadlines.
        require(runtime.submit(request("long-0", "indexed", "aaaaaaaa", 3s)).accepted(),
                "long-0 rejected");
        require(runtime.submit(request("short-0", "indexed", "bbbbbbbb", 25ms)).accepted(),
                "short-0 rejected");
        require(runtime.submit(request("long-1", "indexed", "cccccccc", 3s)).accepted(),
                "long-1 rejected");
        require(runtime.submit(request("short-1", "indexed", "dddddddd", 15ms)).accepted(),
                "short-1 rejected");
        require(runtime.submit(request("long-2", "indexed", "eeeeeeee", 3s)).accepted(),
                "long-2 rejected");
        require(runtime.submit(request("short-2", "indexed", "ffffffff", 20ms)).accepted(),
                "short-2 rejected");
        require(runtime.submit(request("long-3", "indexed", "gggggggg", 3s)).accepted(),
                "long-3 rejected");
        require(runtime.submit(request("long-4", "indexed", "hhhhhhhh", 3s)).accepted(),
                "long-4 rejected");

        require(runtime.submit(request("overflow", "indexed", "xxxxxxxx", 3s)).status ==
                    AdmissionStatus::RejectedCapacity,
                "saturated mixed-deadline queue accepted overflow");

        // Let short-0, short-1, and short-2 expire while queued.
        std::this_thread::sleep_for(60ms);

        // Submitting new requests must trigger min-heap expiration and reclaim capacity & bytes.
        require(runtime.submit(request("reclaimed-0", "indexed", "11111111", 3s)).accepted(),
                "reclaimed-0 rejected after short deadlines expired");
        require(runtime.submit(request("reclaimed-1", "indexed", "22222222", 3s)).accepted(),
                "reclaimed-1 rejected after short deadlines expired");
        require(runtime.submit(request("reclaimed-2", "indexed", "33333333", 3s)).accepted(),
                "reclaimed-2 rejected after short deadlines expired");

        for (const char *expired_id : {"short-0", "short-1", "short-2"}) {
            const ResultLookup expired = runtime.wait("indexed", expired_id, 1s);
            require(expired.status == LookupStatus::Ready &&
                        expired.result.status == TerminalStatus::DeadlineExceeded &&
                        expired.result.detail == "deadline_exceeded_while_queued",
                    std::string("mixed-deadline request did not expire as expected: ") +
                        expired_id);
        }

        // Cancel queued entries at front, middle, and back of the queue.
        for (const char *cancel_id : {"long-0", "long-2", "reclaimed-2"}) {
            require(runtime.cancel("indexed", cancel_id),
                    std::string("queued cancel failed for ") + cancel_id);
            require(!runtime.cancel("indexed", cancel_id),
                    std::string("duplicate queued cancel succeeded for ") + cancel_id);
            const ResultLookup cancelled = runtime.wait("indexed", cancel_id, 1s);
            require(cancelled.status == LookupStatus::Ready &&
                        cancelled.result.status == TerminalStatus::Cancelled &&
                        cancelled.result.detail == "cancelled_while_queued",
                    std::string("queued cancel produced wrong result for ") + cancel_id);
        }

        {
            std::lock_guard<std::mutex> lock(gate_mutex);
            release_blocker = true;
        }
        gate_cv.notify_all();

        for (const char *live_id :
             {"blocker", "long-1", "long-3", "long-4", "reclaimed-0", "reclaimed-1"}) {
            const ResultLookup res = runtime.wait("indexed", live_id, 1s);
            require(res.status == LookupStatus::Ready &&
                        res.result.status == TerminalStatus::Succeeded,
                    std::string("remaining live request did not succeed: ") + live_id);
        }
        require(runtime.shutdown(1s), "indexed runtime did not shut down gracefully");
    }

    // Part C: Deterministic FIFO result eviction
    {
        RuntimeLimits limits = limitsFor("fifo-evict");
        limits.worker_threads = 1;
        limits.queue_capacity = 8;
        limits.max_in_flight = 9;
        limits.completed_result_capacity = 3;
        limits.max_request_bytes = 32;
        limits.max_response_bytes = 32;
        limits.max_retained_result_bytes = 256;
        ServingRuntime runtime(limits, [](const Request &value, const CancellationToken &) {
            return HandlerResult::succeeded("out-" + value.payload);
        });
        for (int i = 0; i < 6; ++i) {
            require(
                runtime
                    .submit(request("evict-" + std::to_string(i), "fifo-evict", std::to_string(i)))
                    .accepted(),
                "fifo eviction request rejected");
        }
        const ResultLookup last = runtime.wait("fifo-evict", "evict-5", 1s);
        require(last.status == LookupStatus::Ready && last.result.output == "out-5",
                "latest fifo eviction request did not succeed");
        for (int i = 0; i < 3; ++i) {
            require(runtime.wait("fifo-evict", "evict-" + std::to_string(i), 1ms).status ==
                        LookupStatus::NotFound,
                    "oldest result was not evicted in FIFO order");
        }
        for (int i = 3; i < 5; ++i) {
            const ResultLookup retained =
                runtime.wait("fifo-evict", "evict-" + std::to_string(i), 1s);
            require(retained.status == LookupStatus::Ready &&
                        retained.result.output == "out-" + std::to_string(i),
                    "retained result missing or corrupted");
        }
        const RuntimeMetrics metrics = runtime.metrics();
        require(metrics.result_evictions == 3 && metrics.retained_results == 0 &&
                    metrics.retained_result_bytes == 0,
                "fifo eviction accounting mismatch");
        require(runtime.shutdown(1s), "fifo-evict runtime did not shut down");
    }

    // Part D: Concurrent wait calls on the same request_id
    {
        RuntimeLimits limits = limitsFor("concurrent-wait");
        limits.worker_threads = 1;
        limits.max_request_bytes = 8192;
        limits.max_response_bytes = 8192;
        limits.max_in_flight_request_bytes = 65536;
        limits.max_retained_result_bytes = 65536;
        limits.max_deadline = 5s;

        std::mutex gate_mutex;
        std::condition_variable gate_cv;
        bool started = false;
        bool release = false;
        const std::string expected_payload(4096, 'z');
        ServingRuntime runtime(limits, [&](const Request &value, const CancellationToken &token) {
            std::unique_lock<std::mutex> lock(gate_mutex);
            started = true;
            gate_cv.notify_all();
            gate_cv.wait(lock, [&] { return release || token.stopRequested(); });
            if (token.stopRequested())
                return HandlerResult::failed("cancelled");
            return HandlerResult::succeeded(value.payload);
        });

        require(runtime.submit(request("shared-req", "concurrent-wait", expected_payload, 3s))
                    .accepted(),
                "shared-req rejected");
        {
            std::unique_lock<std::mutex> lock(gate_mutex);
            require(gate_cv.wait_for(lock, 1s, [&] { return started; }),
                    "shared-req did not start");
        }

        constexpr int kWaiters = 4;
        std::vector<ResultLookup> results(kWaiters);
        std::vector<std::thread> waiters;
        waiters.reserve(kWaiters);
        for (int i = 0; i < kWaiters; ++i) {
            waiters.emplace_back([&, i] {
                results[static_cast<std::size_t>(i)] =
                    runtime.wait("concurrent-wait", "shared-req", 3s);
            });
        }
        std::this_thread::sleep_for(20ms);
        {
            std::lock_guard<std::mutex> lock(gate_mutex);
            release = true;
        }
        gate_cv.notify_all();
        for (auto &waiter : waiters)
            waiter.join();

        for (int i = 0; i < kWaiters; ++i) {
            const auto &lookup = results[static_cast<std::size_t>(i)];
            require(lookup.status == LookupStatus::Ready &&
                        lookup.result.status == TerminalStatus::Succeeded &&
                        lookup.result.output == expected_payload,
                    "concurrent waiter did not receive complete shared result");
        }
        const RuntimeMetrics metrics = runtime.metrics();
        require(metrics.retained_results == 0 && metrics.retained_result_bytes == 0,
                "concurrent wait left retained result accounting nonzero");
        require(runtime.shutdown(1s), "concurrent-wait runtime did not shut down");
    }
}

void backlogScaleNoQuadraticGrowth() {
    auto runBatch = [](int count) -> double {
        RuntimeLimits limits;
        limits.tenant_scope = "scale";
        limits.worker_threads = 2;
        limits.queue_capacity = 4096;
        limits.max_in_flight = 4098;
        limits.completed_result_capacity = 4096;
        limits.max_request_bytes = 512;
        limits.max_response_bytes = 512;
        limits.max_in_flight_request_bytes = 64 * 1024 * 1024;
        limits.max_retained_result_bytes = 64 * 1024 * 1024;
        limits.max_deadline = 30s;

        std::mutex gate_mutex;
        std::condition_variable gate_cv;
        int gated_started = 0;
        bool release_gates = false;
        ServingRuntime runtime(limits, [&](const Request &value, const CancellationToken &token) {
            if (value.request_id == "gate-0" || value.request_id == "gate-1") {
                std::unique_lock<std::mutex> lock(gate_mutex);
                ++gated_started;
                gate_cv.notify_all();
                gate_cv.wait(lock, [&] { return release_gates || token.stopRequested(); });
            }
            if (token.stopRequested())
                return HandlerResult::failed("cancelled");
            return HandlerResult::succeeded(value.payload);
        });

        require(runtime.submit(request("gate-0", "scale", "g", 20s)).accepted(), "gate-0 rejected");
        require(runtime.submit(request("gate-1", "scale", "g", 20s)).accepted(), "gate-1 rejected");
        {
            std::unique_lock<std::mutex> lock(gate_mutex);
            require(gate_cv.wait_for(lock, 2s, [&] { return gated_started == 2; }),
                    "scale gate workers did not start");
        }

        std::vector<std::string> ids;
        ids.reserve(static_cast<std::size_t>(count));
        for (int i = 0; i < count; ++i)
            ids.push_back("scale-" + std::to_string(i));
        const std::string payload(256, 's');

        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < count; ++i) {
            require(runtime.submit(request(ids[static_cast<std::size_t>(i)], "scale", payload, 20s))
                        .accepted(),
                    "scale submit rejected");
        }
        // Cancel every 8th queued request while all `count` items are queued.
        for (int i = 0; i < count; i += 8) {
            require(runtime.cancel("scale", ids[static_cast<std::size_t>(i)]),
                    "scale queued cancel failed");
        }
        {
            std::lock_guard<std::mutex> lock(gate_mutex);
            release_gates = true;
        }
        gate_cv.notify_all();
        require(runtime.wait("scale", "gate-0", 10s).result.status == TerminalStatus::Succeeded,
                "gate-0 failed");
        require(runtime.wait("scale", "gate-1", 10s).result.status == TerminalStatus::Succeeded,
                "gate-1 failed");

        // Wait in reverse order to exercise O(1) completed_order unlinking.
        for (int i = count - 1; i >= 0; --i) {
            const ResultLookup res = runtime.wait("scale", ids[static_cast<std::size_t>(i)], 15s);
            require(res.status == LookupStatus::Ready, "scale wait timed out");
            if (i % 8 == 0) {
                require(res.result.status == TerminalStatus::Cancelled,
                        "cancelled scale request had wrong status");
            } else {
                require(res.result.status == TerminalStatus::Succeeded &&
                            res.result.output.size() == 256,
                        "completed scale request had wrong status or payload");
            }
        }
        const auto end = std::chrono::steady_clock::now();
        const RuntimeMetrics metrics = runtime.metrics();
        require(metrics.retained_results == 0 && metrics.retained_result_bytes == 0 &&
                    metrics.in_flight == 0 && metrics.in_flight_request_bytes == 0,
                "scale metrics accounting mismatch");
        require(runtime.shutdown(5s), "scale runtime did not shut down");
        return std::chrono::duration<double, std::milli>(end - start).count();
    };

    const double small_ms = runBatch(500);
    const double large_ms = runBatch(4000);
    // An 8x larger backlog grows >30x under O(N^2) linear scans, whereas
    // O(N log N) indexed queues grow ~6-12x even under sanitizers.
    const double baseline_ms = small_ms > 0.5 ? small_ms : 0.5;
    require(large_ms < baseline_ms * 22.0 && large_ms < 5000.0,
            "4,000-request backlog exhibited quadratic growth (small_ms=" +
                std::to_string(small_ms) + ", large_ms=" + std::to_string(large_ms) + ")");
}

} // namespace

int main() {
    validationAndIsolation();
    capacityCancellationAndDrain();
    inFlightQuotaAndRunningCancellation();
    deadlinesFaultsAndResponseQuota();
    boundedResultRetention();
    forcedShutdownAndRestart();
    destructorCancellation();
    mixedDeadlinesCancellationEvictionAndConcurrentWait();
    backlogScaleNoQuadraticGrowth();
    std::cout << "PASS serving runtime deadlines cancellation backpressure quotas isolation health metrics restart and graceful shutdown\n";
    return 0;
}
