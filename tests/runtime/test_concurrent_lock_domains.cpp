#include "runtime/ImmutableModelInternal.h"
#include "runtime/ShorthandRuntime.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace iv = shorthand::runtime::immutable_v1;
namespace ai = shorthand::ai;
using Clock = std::chrono::steady_clock;
using Path = std::filesystem::path;

namespace {

void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

std::string readFile(const Path &path) {
    std::ifstream file(path, std::ios::binary);
    check(bool(file), "fixture_open_failed");
    return {std::istreambuf_iterator<char>(file), {}};
}

ai::ModelSpec makeSpec(const std::string &name, std::size_t dim) {
    ai::ModelSpec model;
    model.name = name;
    model.path = "immutable-in-memory.onnx";
    model.format = ai::ModelFormat::Onnx;
    model.precision = "float32";
    model.backend_preference = {ai::BackendKind::OnnxRuntimeCPU};
    model.allow_fallback = false;
    model.input.name = "X";
    model.input.element_type = ai::ElementType::Float32;
    model.input.shape = {1, static_cast<int64_t>(dim)};
    model.input.element_count = dim;
    model.output = model.input;
    model.output.name = "Y";
    return model;
}

void registerCAbiModel(const Path &path, std::size_t dim) {
    const std::string shape = "1," + std::to_string(dim);
    const std::string count = std::to_string(dim);
    check(short_ai_register_model("heavy", "onnx", path.string().c_str(), "matmul_chain", "float32",
                                  shape.c_str(), shape.c_str(),
                                  "onnxruntime_cpu") == SHORTHAND_RUNTIME_OK,
          "register_heavy_model");
    check(short_ai_register_tensor("x", "float32", shape.c_str(), "2", count.c_str()) ==
              SHORTHAND_RUNTIME_OK,
          "register_heavy_input");
    check(short_ai_register_tensor("y", "float32", shape.c_str(), "2", count.c_str()) ==
              SHORTHAND_RUNTIME_OK,
          "register_heavy_output");
}

struct BenchmarkResult {
    double single_thread_ips = 0.0;
    double multi_thread_ips = 0.0;
    double speedup = 0.0;
};

BenchmarkResult benchmarkCAbiInfer(const Path &heavy_path, std::size_t dim, int workers,
                                   int iters_per_worker) {
    check(short_runtime_reset() == SHORTHAND_RUNTIME_OK, "bench_cabi_reset");
    registerCAbiModel(heavy_path, dim);

    // Warm up session and route cache.
    std::vector<float> warm_in(dim, 1.0f), warm_out(dim, 0.0f);
    int warm_count = 0;
    check(short_ai_infer_f32("heavy", "x", warm_in.data(), static_cast<int>(dim), "y",
                             warm_out.data(), static_cast<int>(dim),
                             &warm_count) == SHORTHAND_RUNTIME_OK,
          "bench_cabi_warmup");
    check(warm_count == static_cast<int>(dim), "bench_cabi_warmup_count");

    auto runWorkers = [&](int num_threads) -> double {
        std::promise<void> go;
        auto start_signal = go.get_future().share();
        std::atomic<int> ready{0};
        std::vector<std::future<void>> futures;
        futures.reserve(num_threads);
        for (int t = 0; t < num_threads; ++t) {
            futures.push_back(std::async(std::launch::async, [&, t] {
                std::vector<float> in(dim, 1.0f + 0.01f * static_cast<float>(t));
                std::vector<float> out(dim, -999.0f);
                ready.fetch_add(1, std::memory_order_acq_rel);
                start_signal.wait();
                for (int i = 0; i < iters_per_worker; ++i) {
                    int out_count = 0;
                    const int st =
                        short_ai_infer_f32("heavy", "x", in.data(), static_cast<int>(dim), "y",
                                           out.data(), static_cast<int>(dim), &out_count);
                    check(st == SHORTHAND_RUNTIME_OK && out_count == static_cast<int>(dim),
                          "bench_cabi_infer_failed");
                    check(std::abs(out[0] - in[0]) < 1e-3f, "bench_cabi_value_mismatch");
                }
            }));
        }
        while (ready.load(std::memory_order_acquire) < num_threads)
            std::this_thread::yield();
        const auto t0 = Clock::now();
        go.set_value();
        for (auto &f : futures)
            f.get();
        const auto t1 = Clock::now();
        const double sec = std::chrono::duration<double>(t1 - t0).count();
        return static_cast<double>(num_threads * iters_per_worker) / sec;
    };

    BenchmarkResult res;
    res.single_thread_ips = runWorkers(1);
    res.multi_thread_ips = runWorkers(workers);
    res.speedup = res.multi_thread_ips / res.single_thread_ips;
    return res;
}

BenchmarkResult benchmarkImmutableInfer(const Path &heavy_path, std::size_t dim, int workers,
                                        int iters_per_worker) {
    check(short_runtime_reset() == SHORTHAND_RUNTIME_OK, "bench_imm_reset");
    const auto bytes = readFile(heavy_path);
    const auto digest = readFile(heavy_path.string() + ".sha256");
    auto bound = iv::bind(makeSpec("heavy_imm", dim), bytes.data(), bytes.size(), digest);
    check(bound.handle.generation != 0, bound.error.c_str());

    // Warm up.
    std::vector<float> warm_in(dim, 1.0f), warm_out(dim, 0.0f);
    auto wr = iv::infer(bound.handle, warm_in.data(), dim, warm_out.data(), dim);
    check(wr.status == ai::InferenceStatus::Success && wr.output_elements == dim,
          "bench_imm_warmup");

    auto runWorkers = [&](int num_threads) -> double {
        std::promise<void> go;
        auto start_signal = go.get_future().share();
        std::atomic<int> ready{0};
        std::vector<std::future<void>> futures;
        futures.reserve(num_threads);
        for (int t = 0; t < num_threads; ++t) {
            futures.push_back(std::async(std::launch::async, [&, t] {
                std::vector<float> in(dim, 1.0f + 0.01f * static_cast<float>(t));
                std::vector<float> out(dim, -999.0f);
                ready.fetch_add(1, std::memory_order_acq_rel);
                start_signal.wait();
                for (int i = 0; i < iters_per_worker; ++i) {
                    const auto r = iv::infer(bound.handle, in.data(), dim, out.data(), dim);
                    check(r.status == ai::InferenceStatus::Success && r.output_elements == dim,
                          "bench_imm_infer_failed");
                    check(std::abs(out[0] - in[0]) < 1e-3f, "bench_imm_value_mismatch");
                }
            }));
        }
        while (ready.load(std::memory_order_acquire) < num_threads)
            std::this_thread::yield();
        const auto t0 = Clock::now();
        go.set_value();
        for (auto &f : futures)
            f.get();
        const auto t1 = Clock::now();
        const double sec = std::chrono::duration<double>(t1 - t0).count();
        return static_cast<double>(num_threads * iters_per_worker) / sec;
    };

    BenchmarkResult res;
    res.single_thread_ips = runWorkers(1);
    res.multi_thread_ips = runWorkers(workers);
    res.speedup = res.multi_thread_ips / res.single_thread_ips;
    check(iv::release(bound.handle), "bench_imm_release");
    return res;
}

void testTelemetryAndBindNonBlocking(const Path &heavy_path, const Path &padded_16m_path,
                                     std::size_t dim) {
    check(short_runtime_reset() == SHORTHAND_RUNTIME_OK, "nonblock_reset");
    registerCAbiModel(heavy_path, dim);

    const auto heavy_bytes = readFile(heavy_path);
    const auto heavy_digest = readFile(heavy_path.string() + ".sha256");
    auto initial_bound = iv::bind(makeSpec("imm_initial", dim), heavy_bytes.data(),
                                  heavy_bytes.size(), heavy_digest);
    check(initial_bound.handle.generation != 0, initial_bound.error.c_str());

    // Warm up C ABI path.
    std::vector<float> warm_in(dim, 2.0f), warm_out(dim, 0.0f);
    int warm_count = 0;
    check(short_ai_infer_f32("heavy", "x", warm_in.data(), static_cast<int>(dim), "y",
                             warm_out.data(), static_cast<int>(dim),
                             &warm_count) == SHORTHAND_RUNTIME_OK,
          "nonblock_warmup");

    const auto padded_bytes = readFile(padded_16m_path);
    const auto padded_digest = readFile(padded_16m_path.string() + ".sha256");

    // 1. Verify telemetry scrapes and immutable_v1::infer complete *during* a 16 MiB bind.
    std::atomic<bool> stop_poller{false};
    std::atomic<std::int64_t> bind_start_ns{0};
    std::atomic<std::int64_t> bind_end_ns{0};
    std::atomic<int> telemetry_during_bind{0};
    std::atomic<int> infer_during_bind{0};
    std::vector<double> scrape_us;

    auto nowNs = []() -> std::int64_t {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch())
            .count();
    };

    // Start background heavy short_ai_infer_f32 workers to create active inference load.
    std::atomic<bool> stop_infer_workers{false};
    std::vector<std::future<void>> infer_workers;
    for (int w = 0; w < 2; ++w) {
        infer_workers.push_back(std::async(std::launch::async, [&, w] {
            std::vector<float> in(dim, 1.0f + static_cast<float>(w));
            std::vector<float> out(dim, 0.0f);
            while (!stop_infer_workers.load(std::memory_order_acquire)) {
                int cnt = 0;
                const int st = short_ai_infer_f32("heavy", "x", in.data(), static_cast<int>(dim),
                                                  "y", out.data(), static_cast<int>(dim), &cnt);
                check(st == SHORTHAND_RUNTIME_OK && cnt == static_cast<int>(dim),
                      "bg_cabi_infer_failed");
            }
        }));
    }

    auto poller = std::async(std::launch::async, [&] {
        std::vector<float> in(dim, 3.0f), out(dim, 0.0f);
        while (!stop_poller.load(std::memory_order_acquire)) {
            const auto s0 = Clock::now();
            const char *prom = short_runtime_prometheus_metrics();
            const char *obs = short_runtime_observability_json();
            (void)short_runtime_infer_count();
            const auto s1 = Clock::now();
            check(prom != nullptr && std::strstr(prom, "shorthand_runtime_infer_total") != nullptr,
                  "nonblock_prom_malformed");
            check(obs != nullptr &&
                      std::strstr(obs, "shorthand.runtime.observability.v1") != nullptr,
                  "nonblock_obs_malformed");
            const double us = std::chrono::duration<double, std::micro>(s1 - s0).count();
            scrape_us.push_back(us);

            const auto bs = bind_start_ns.load(std::memory_order_acquire);
            const auto be = bind_end_ns.load(std::memory_order_acquire);
            const auto now = nowNs();
            if (bs > 0 && be == 0 && now > bs) {
                telemetry_during_bind.fetch_add(1, std::memory_order_relaxed);
                auto r = iv::infer(initial_bound.handle, in.data(), dim, out.data(), dim);
                if (r.status == ai::InferenceStatus::Success &&
                    bind_end_ns.load(std::memory_order_acquire) == 0) {
                    infer_during_bind.fetch_add(1, std::memory_order_relaxed);
                }
            }
        }
    });

    // Give poller a moment to spin up.
    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    // Perform 16 MiB bind (copy + SHA-256 + envelope validation + prepare).
    bind_start_ns.store(nowNs(), std::memory_order_release);
    auto new_bound =
        iv::bind(makeSpec("imm_16m", 4), padded_bytes.data(), padded_bytes.size(), padded_digest);
    bind_end_ns.store(nowNs(), std::memory_order_release);
    check(new_bound.handle.generation > initial_bound.handle.generation, new_bound.error.c_str());

    const double bind_ms = static_cast<double>(bind_end_ns.load() - bind_start_ns.load()) / 1e6;

    stop_poller.store(true, std::memory_order_release);
    poller.get();
    stop_infer_workers.store(true, std::memory_order_release);
    for (auto &f : infer_workers)
        f.get();

    check(!scrape_us.empty(), "no_telemetry_scrapes_recorded");
    std::sort(scrape_us.begin(), scrape_us.end());
    const double median_us = scrape_us[scrape_us.size() / 2];
    const double p95_us = scrape_us[(scrape_us.size() * 95) / 100];

    std::cout << std::fixed << std::setprecision(2) << "TELEMETRY_NONBLOCK bind_16m_ms=" << bind_ms
              << " scrapes=" << scrape_us.size() << " median_us=" << median_us
              << " p95_us=" << p95_us << " telemetry_during_bind=" << telemetry_during_bind.load()
              << " infer_during_bind=" << infer_during_bind.load() << "\n";

    // Anti-serialization regression assertions:
    // If bind or inference held one global mutex, telemetry could not complete during 16 MiB bind.
    check(telemetry_during_bind.load() > 0, "regression_telemetry_blocked_during_16m_bind");
    check(infer_during_bind.load() > 0, "regression_immutable_infer_blocked_during_16m_bind");
    check(median_us < 5000.0, "regression_telemetry_median_latency_too_high");

    check(iv::release(new_bound.handle), "nonblock_release");
    check(short_runtime_reset() == SHORTHAND_RUNTIME_OK, "nonblock_final_reset");
    std::cout << "PASS non-blocking telemetry and 16 MiB bind concurrency gate\n";
}

void testConcurrentLifecycleStress(const Path &id_path, const Path &neg_path) {
    check(short_runtime_reset() == SHORTHAND_RUNTIME_OK, "stress_reset");
    const auto id_bytes = readFile(id_path);
    const auto id_digest = readFile(id_path.string() + ".sha256");
    const auto neg_bytes = readFile(neg_path);
    const auto neg_digest = readFile(neg_path.string() + ".sha256");

    auto regCAbi = [&](const Path &p) {
        check(short_ai_register_model("m", "onnx", p.string().c_str(), "stress", "float32", "1,4",
                                      "1,4", "onnxruntime_cpu") == SHORTHAND_RUNTIME_OK,
              "stress_reg_model");
        check(short_ai_register_tensor("x", "float32", "1,4", "2", "4") == SHORTHAND_RUNTIME_OK,
              "stress_reg_x");
        check(short_ai_register_tensor("y", "float32", "1,4", "2", "4") == SHORTHAND_RUNTIME_OK,
              "stress_reg_y");
    };
    regCAbi(id_path);

    auto initial = iv::bind(makeSpec("stress_imm", 4), id_bytes.data(), id_bytes.size(), id_digest);
    check(initial.handle.generation != 0, initial.error.c_str());

    std::atomic<std::uint64_t> active_gen{initial.handle.generation};
    std::atomic<bool> stop{false};
    std::atomic<int> cabi_ok{0}, imm_ok{0}, scrapes{0};

    std::vector<std::future<void>> workers;

    // 2 workers calling short_ai_infer_f32
    for (int w = 0; w < 2; ++w) {
        workers.push_back(std::async(std::launch::async, [&] {
            const float in[4] = {1.0f, -2.0f, 3.0f, -4.0f};
            while (!stop.load(std::memory_order_acquire)) {
                float out[4] = {7.0f, 7.0f, 7.0f, 7.0f};
                int cnt = -1;
                const int st = short_ai_infer_f32("m", "x", in, 4, "y", out, 4, &cnt);
                if (st == SHORTHAND_RUNTIME_OK) {
                    check(cnt == 4 && (out[0] == 1.0f || out[0] == -1.0f), "stress_cabi_status");
                    const float sign = out[0];
                    for (int k = 0; k < 4; ++k)
                        check(out[k] == sign * in[k], "stress_cabi_torn_output");
                    cabi_ok.fetch_add(1, std::memory_order_relaxed);
                } else {
                    check(cnt == 0 && out[0] == 7.0f && out[3] == 7.0f, "stress_cabi_rollback");
                }
            }
        }));
    }

    // 2 workers calling immutable_v1::infer
    for (int w = 0; w < 2; ++w) {
        workers.push_back(std::async(std::launch::async, [&] {
            const float in[4] = {1.0f, -2.0f, 3.0f, -4.0f};
            while (!stop.load(std::memory_order_acquire)) {
                float out[4] = {9.0f, 9.0f, 9.0f, 9.0f};
                const auto r =
                    iv::infer({active_gen.load(std::memory_order_acquire)}, in, 4, out, 4);
                if (r.status == ai::InferenceStatus::Success) {
                    check(r.output_elements == 4 && (out[0] == 1.0f || out[0] == -1.0f),
                          "stress_imm_status");
                    const float sign = out[0];
                    for (int k = 0; k < 4; ++k)
                        check(out[k] == sign * in[k], "stress_imm_torn_output");
                    imm_ok.fetch_add(1, std::memory_order_relaxed);
                } else {
                    check(r.reason == "stale_immutable_handle" && out[0] == 9.0f && out[3] == 9.0f,
                          "stress_imm_rollback");
                }
            }
        }));
    }

    // 1 telemetry scraper thread
    workers.push_back(std::async(std::launch::async, [&] {
        while (!stop.load(std::memory_order_acquire)) {
            const char *prom = short_runtime_prometheus_metrics();
            const char *obs = short_runtime_observability_json();
            const char *otlp = short_runtime_otlp_spans_json();
            const char *tel = short_runtime_last_infer_telemetry_json();
            check(prom && std::strstr(prom, "shorthand_runtime_infer_total"), "stress_prom");
            check(obs && std::strstr(obs, "shorthand.runtime.observability.v1"), "stress_obs");
            check(otlp && std::strstr(otlp, "shorthand.runtime.otlp_spans.v1"), "stress_otlp");
            check(tel != nullptr, "stress_tel");
            (void)short_runtime_model_count();
            (void)short_runtime_tensor_count();
            (void)short_runtime_infer_count();
            (void)short_runtime_infer_success_count();
            scrapes.fetch_add(1, std::memory_order_relaxed);
        }
    }));

    // Main thread drives bind / release / register / reset cycles
    for (int turn = 0; turn < 24; ++turn) {
        if (turn % 3 == 0) {
            check(short_runtime_reset() == SHORTHAND_RUNTIME_OK, "stress_loop_reset");
            regCAbi(turn % 2 ? neg_path : id_path);
        } else if (turn % 3 == 1) {
            (void)iv::release({active_gen.load(std::memory_order_acquire)});
        }
        const auto &bytes = (turn % 2) ? neg_bytes : id_bytes;
        const auto &digest = (turn % 2) ? neg_digest : id_digest;
        auto next = iv::bind(makeSpec("stress_imm", 4), bytes.data(), bytes.size(), digest);
        check(next.handle.generation != 0, next.error.c_str());
        active_gen.store(next.handle.generation, std::memory_order_release);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }

    stop.store(true, std::memory_order_release);
    for (auto &f : workers)
        f.get();
    check(short_runtime_reset() == SHORTHAND_RUNTIME_OK, "stress_final_reset");
    std::cout << "PASS concurrent bind/infer/release/reset/telemetry stress cabi_ok="
              << cabi_ok.load() << " imm_ok=" << imm_ok.load() << " scrapes=" << scrapes.load()
              << "\n";
}

} // namespace

int main(int argc, char **argv) {
    try {
        if (argc < 3) {
            std::cerr << "usage: test_concurrent_lock_domains <mode: full|bench|stress> "
                         "<fixture_dir> [expect_scaling: 0|1]\n";
            return 2;
        }
        const std::string mode = argv[1];
        const Path dir = argv[2];
        const bool expect_scaling = argc >= 4 ? (std::string(argv[3]) == "1") : true;
        const Path heavy_path = dir / "heavy_matmul.onnx";
        const Path padded_16m_path = dir / "limit_16m.onnx";
        const Path id_path = dir / "identity_4.onnx";
        const Path neg_path = dir / "neg_4.onnx";
        constexpr std::size_t kHeavyDim = 256;

        if (mode == "bench" || mode == "full") {
            const int hw = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
            const int workers = std::min(4, hw);
            const int iters = 120;
            const auto cabi = benchmarkCAbiInfer(heavy_path, kHeavyDim, workers, iters);
            const auto imm = benchmarkImmutableInfer(heavy_path, kHeavyDim, workers, iters);
            std::cout << std::fixed << std::setprecision(2) << "BENCH_CABI workers=" << workers
                      << " single_ips=" << cabi.single_thread_ips
                      << " multi_ips=" << cabi.multi_thread_ips << " speedup=" << cabi.speedup
                      << "\n";
            std::cout << std::fixed << std::setprecision(2) << "BENCH_IMMUTABLE workers=" << workers
                      << " single_ips=" << imm.single_thread_ips
                      << " multi_ips=" << imm.multi_thread_ips << " speedup=" << imm.speedup
                      << "\n";
            if (expect_scaling && workers >= 4) {
                check(cabi.speedup >= 1.5, "regression_cabi_infer_serialized_no_multicore_scaling");
                check(imm.speedup >= 1.5,
                      "regression_immutable_infer_serialized_no_multicore_scaling");
            }
            std::cout << "PASS multi-threaded inference throughput scaling\n";
        }
        if (mode == "full") {
            testTelemetryAndBindNonBlocking(heavy_path, padded_16m_path, kHeavyDim);
        }
        if (mode == "stress" || mode == "full") {
            testConcurrentLifecycleStress(id_path, neg_path);
        }
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "FAIL: " << error.what() << "\n";
        return 1;
    }
}
