#include "aot/AotSupport.h"
#include "ai_runtime/ProductionBackendQualification.h"
#include <atomic>
#include <cassert>
#include <cfenv>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <thread>
#include <vector>
#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

static std::atomic<bool> track{false};
static std::atomic<unsigned> allocations{0};
void *operator new(std::size_t n) {
    if(track.load()) ++allocations;
    if(void *p=std::malloc(n?n:1)) return p;
    throw std::bad_alloc();
}
void *operator new[](std::size_t n) { return ::operator new(n); }
[[gnu::noinline]] void operator delete(void *p) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete[](void *p) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete(void *p,std::size_t) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete[](void *p,std::size_t) noexcept { std::free(p); }
static void env(const char *name,const char *value) {
#ifdef _WIN32
    _putenv_s(name,value?value:"");
#else
    if(value) setenv(name,value,1); else unsetenv(name);
#endif
}
int main() {
    using namespace shorthand::ai;
    for(const char *key:hardwareRoutingPolicyEnvironmentNames()) env(key,nullptr);
    env("SHORTHAND_ALLOW_UNQUALIFIED_BACKEND_HARDWARE",nullptr);
    sh_aot_v1_refresh_policy();
    float input[4]={1,2,3,4}, output[4]={9,9,9,9}, work[4]={5,6,7,8};
    auto prepare=[&] {return sh_aot_v1_prepare(input,4,output,4,work,4,4,4);};
    assert(prepare()==(productionBackendPlatformQualified()?0:3));
    env("SHORTHAND_ALLOW_UNQUALIFIED_BACKEND_HARDWARE","true");
    sh_aot_v1_refresh_policy();
    assert(prepare()==0);
    assert(sh_aot_v1_prepare(input,4,input,4,work,4,4,4)==0);
    float partial[6]={1,2,3,4,5,6};
    assert(sh_aot_v1_prepare(partial,4,partial+1,4,work,4,4,4)==0);
    assert(sh_aot_v1_prepare(input,4,output,4,input,4,4,4)==1);
    assert(sh_aot_v1_prepare(input,4,output,4,output,4,4,4)==1);
    assert(sh_aot_v1_prepare(nullptr,4,output,4,work,4,4,4)==1);
    assert(sh_aot_v1_prepare(input,0,output,4,work,4,0,4)==1);
    assert(sh_aot_v1_prepare(input,4,output,4,work,3,4,4)==1);
    assert(sh_aot_v1_prepare(input,4,output,4,work,4,3,4)==1);
    assert(sh_aot_v1_prepare(input,UINT64_MAX,output,4,work,4,UINT64_MAX,4)==1);
    assert(sh_aot_v1_prepare(reinterpret_cast<float *>(UINTPTR_MAX-3),4,output,4,work,4,4,4)==1);
    assert(sh_aot_v1_prepare(reinterpret_cast<float *>(reinterpret_cast<char *>(input)+1),4,output,4,work,4,4,4)==1);
    for (float value :
         {std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(),
          std::numeric_limits<float>::quiet_NaN()}) {
        input[2]=value; assert(prepare()==2); input[2]=3;
        work[2]=value; assert(sh_aot_v1_commit(output,4,work,4)==2); assert(output[0]==9 && output[3]==9); work[2]=7;
    }
    // Non-finite tail-element checks across non-SIMD-multiple lengths.
    for (uint64_t n : {uint64_t(1), uint64_t(3), uint64_t(5), uint64_t(7), uint64_t(15),
                       uint64_t(17), uint64_t(33)}) {
        std::vector<float> tin(n, 1.0f), tout(n, 9.0f), twork(n, 2.0f);
        int32_t direct = -1;
        assert(sh_aot_v1_prepare(tin.data(), n, tout.data(), n, twork.data(), n, n, n) == 0);
        assert(sh_aot_v1_prepare_direct(tin.data(), n, tout.data(), n, twork.data(), n, n, n, 2.0f,
                                        &direct) == 0 &&
               direct == 1);
        for (float bad :
             {std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(),
              std::numeric_limits<float>::quiet_NaN()}) {
            tin[n - 1] = bad;
            assert(sh_aot_v1_prepare(tin.data(), n, tout.data(), n, twork.data(), n, n, n) == 2);
            direct = -1;
            assert(sh_aot_v1_prepare_direct(tin.data(), n, tout.data(), n, twork.data(), n, n, n,
                                            2.0f, &direct) == 2 &&
                   direct == 0);
            assert(tout[0] == 9.0f && tout[n - 1] == 9.0f);
            tin[n - 1] = 1.0f;
            twork[n - 1] = bad;
            assert(sh_aot_v1_commit(tout.data(), n, twork.data(), n) == 2);
            assert(tout[0] == 9.0f && tout[n - 1] == 9.0f);
            twork[n - 1] = 2.0f;
        }
        // Tail element exceeding safe bound falls back to staged workspace.
        tin[n - 1] = -2.5f;
        direct = -1;
        assert(sh_aot_v1_prepare_direct(tin.data(), n, tout.data(), n, twork.data(), n, n, n, 2.0f,
                                        &direct) == 0 &&
               direct == 0);
        tin[n - 1] = 1.0f;
    }
    // Direct-output eligibility and fallback checks.
    {
        int32_t direct = -1;
        assert(sh_aot_v1_prepare_direct(input, 4, output, 4, work, 4, 4, 4, 4.0f, nullptr) == 1);
        assert(sh_aot_v1_prepare_direct(input, 4, output, 4, work, 4, 4, 4, 4.0f, &direct) == 0 &&
               direct == 1);
        assert(sh_aot_v1_prepare_direct(input, 4, output, 4, work, 4, 4, 4, 3.5f, &direct) == 0 &&
               direct == 0);
        assert(sh_aot_v1_prepare_direct(input, 4, output, 4, work, 4, 4, 4, -1.0f, &direct) == 0 &&
               direct == 0);
        assert(sh_aot_v1_prepare_direct(input, 4, output, 4, work, 4, 4, 4,
                                        std::numeric_limits<float>::quiet_NaN(), &direct) == 0 &&
               direct == 0);
        assert(sh_aot_v1_prepare_direct(input, 4, output, 4, work, 4, 4, 4,
                                        std::numeric_limits<float>::infinity(), &direct) == 0 &&
               direct == 0);
        assert(sh_aot_v1_prepare_direct(input, 4, input, 4, work, 4, 4, 4, 10.0f, &direct) == 0 &&
               direct == 0);
        assert(sh_aot_v1_prepare_direct(partial, 4, partial + 1, 4, work, 4, 4, 4, 10.0f,
                                        &direct) == 0 &&
               direct == 0);
    }
    assert(sh_aot_v1_commit(output,4,work,3)==1);
    assert(sh_aot_v1_commit(work,4,work,4)==1);
    // Verify policy caching: mutation takes effect only after sh_aot_v1_refresh_policy().
    env("SHORTHAND_DEVICE_DENY", "cpu");
    assert(prepare() == 0);
    sh_aot_v1_refresh_policy();
    assert(prepare() == 3);
    for (const char *deny : {"cpu", "CPU", "gpu,cpu"}) {
        env("SHORTHAND_DEVICE_DENY", deny);
        sh_aot_v1_refresh_policy();
        assert(prepare() == 3);
    }
    env("SHORTHAND_DEVICE_DENY",nullptr);
    env("SHORTHAND_ALLOW_CPU_FALLBACK", "false");
    sh_aot_v1_refresh_policy();
    assert(prepare() == 3);
    env("SHORTHAND_DEVICE_OVERRIDE", "cpu");
    sh_aot_v1_refresh_policy();
    assert(prepare() == 3);
    env("SHORTHAND_ALLOW_CPU_FALLBACK", "true");
    sh_aot_v1_refresh_policy();
    assert(prepare() == 0);
    env("SHORTHAND_DEVICE_OVERRIDE", "gpu");
    sh_aot_v1_refresh_policy();
    assert(prepare() == 0);
    env("SHORTHAND_ALLOW_CPU_FALLBACK", "false");
    sh_aot_v1_refresh_policy();
    assert(prepare() == 3);
    for(const char *key:hardwareRoutingPolicyEnvironmentNames()) env(key,nullptr);
    env("SHORTHAND_MIN_DEVICE_MEMORY_MB", "18446744073709551615");
    sh_aot_v1_refresh_policy();
    assert(prepare() == 3);
    // Configured memory limit is cached after first evaluation with zero hot-path allocations.
    env("SHORTHAND_MIN_DEVICE_MEMORY_MB", "1");
    sh_aot_v1_refresh_policy();
    assert(prepare() == 0);
    allocations = 0;
    track = true;
    for (int i = 0; i < 1000; ++i) {
        assert(prepare() == 0);
    }
    track = false;
    assert(allocations == 0);
    env("SHORTHAND_MIN_DEVICE_MEMORY_MB", nullptr);
    sh_aot_v1_refresh_policy();
    for (int mode : {FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO}) {
        std::fesetround(mode);
        assert(prepare() == 4);
        std::fesetround(FE_TONEAREST);
    }
#if defined(__x86_64__) || defined(_M_X64)
    {
        const unsigned int saved_csr = _mm_getcsr();
        _mm_setcsr(saved_csr | 0x8000U); // FTZ
        assert(prepare() == 4);
        _mm_setcsr(saved_csr | 0x0040U); // DAZ
        assert(prepare() == 4);
        _mm_setcsr(saved_csr);
        assert(prepare() == 0);
    }
#endif
    // Cached CPU policy and vectorized checks allocate nothing on the hot path.
    assert(prepare() == 0);
    allocations=0; track=true;
    for (int i = 0; i < 1000; ++i) {
        int32_t direct = 0;
        assert(prepare() == 0);
        assert(sh_aot_v1_prepare_direct(input, 4, output, 4, work, 4, 4, 4, 10.0f, &direct) == 0 &&
               direct == 1);
        assert(sh_aot_v1_commit(output, 4, work, 4) == 0);
    }
    track=false; assert(allocations==0);
    // Live allocation positive control guards the instrumentation itself.
    track=true; auto *control=::operator new(13); track=false; ::operator delete(control); assert(allocations>0);
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([t] {
            float in[4] = {1, 2, 3, 4}, out[4] = {}, scratch[4] = {4, 3, 2, 1};
            for (int i = 0; i < 1000; ++i) {
                if (t == 0 && (i % 100) == 0)
                    sh_aot_v1_refresh_policy();
                int32_t direct = 0;
                assert(sh_aot_v1_prepare(in, 4, out, 4, scratch, 4, 4, 4) == 0);
                assert(sh_aot_v1_prepare_direct(in, 4, out, 4, scratch, 4, 4, 4, 10.0f, &direct) ==
                           0 &&
                       direct == 1);
                assert(sh_aot_v1_commit(out, 4, scratch, 4) == 0 && out[0] == 4 && out[3] == 1);
            }
        });
    for(auto &thread:threads) thread.join();
    puts("PASS native AOT support: regions, rollback, policy refresh, FP environment, allocation control and concurrency");
}
