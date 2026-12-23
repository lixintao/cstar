// cuda.cpp -- the simulated GPU: CUDA kernels in C*, run on a model of an NVIDIA Tesla T4.
//
// A C* program may contain CUDA kernels :
//     __global__ void vadd(float *a, float *b, float *c, int n) {
//         int i = blockIdx.x * blockDim.x + threadIdx.x;
//         if (i < n) c[i] = a[i] + b[i];
//     }
//     ...  vadd<<<blocks, threads>>>(da, db, dc, n);
// The compiler turns the launch into opcode 119 and threadIdx.x etc. into opcode 120
// (expressions.cpp); __shared__ variables get the level SHLEV (declarations.cpp).
//
// How a launch runs (CUDALAUNCH below).  The kernel runs to completion before the host
// continues (as if every launch were followed by cudaDeviceSynchronize).  Thread blocks run
// one after another; inside a block the threads are grouped into warps of 32 that execute
// in lockstep: at each step the warp picks the smallest program counter among its threads
// and every thread at that PC executes the instruction (threads elsewhere wait: that is
// branch divergence).  __syncthreads() holds a thread until every thread of its block has
// arrived.  Each thread is an ordinary C* process descriptor with its own frame, so every
// existing instruction (op_*.cpp) runs unchanged inside kernels.
//
// How time is modelled (KERNELTIME).  While the warps run, the executor counts what a GPU
// would do: warp instructions issued (weighted to approximate the SASS nvcc generates:
// operand moves are free, multiply+add is one FFMA, loops count as unrolled ~4 times), the
// 32-byte memory sectors each warp instruction touches (coalescing), hits in a per-SM L1
// cache and a shared L2 cache, DRAM traffic (64-byte fetches, write-back of written
// chunks), shared-memory bank conflicts, atomic operations and their serialization on one
// address, and for each warp the time its instructions take when each must wait for the
// values it uses (memory latency).  The kernel time is then
//     launch overhead + smooth max(slowest SM, DRAM time, L2 time, atomic time)
// (a power mean with p = 3), where an SM is limited either by its issue/shared-memory/L1
// throughput or by the latency of its warps (too few warps to hide it).  The constants of the
// model (GpuModel) are those of the Tesla T4 used in the course labs, calibrated against
// measurements on an AWS g4dn.xlarge.  The times are a model, not a cycle-accurate
// simulation: they are meant to rank kernels and explain them, like the real measurements.
//
// One word of C* memory stands for a 4-byte value (float or int) of the GPU.
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <list>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "exec_internal.h"

namespace Cstar
{
    // ------------------------------------------------------------------------------
    // The GPU model: a Tesla T4 (Turing, compute capability 7.5), as in AWS g4dn.
    // ------------------------------------------------------------------------------
    struct GpuModel
    {
        int SMS = 40;                 // streaming multiprocessors
        double GHZ = 1.59;            // SM clock (boost)
        int WARP = 32;
        int MAXTHREADSBLOCK = 1024;
        int MAXTHREADSSM = 1024;      // resident threads per SM
        int MAXBLOCKSSM = 16;         // resident blocks per SM
        int SHAREDBYTESSM = 65536;    // shared memory per SM
        int SHAREDBYTESBLOCK = 49152; // static shared memory per block
        double DRAMGBS = 257.0;       // DRAM bandwidth a streaming kernel reaches (lab 1)
        double L2GBS = 1100.0;        // L2 bandwidth
        long L2BYTES = 4L << 20;      // L2 cache
        long L1BYTES = 32L << 10;     // L1 data cache per SM (the rest of the 96 KB is shared)
        double L1LINECYCLES = 1.8;    // L1/LSU cycles per 128-byte line a warp request touches
        double ISSUE = 2.0;           // warp instructions per cycle per SM (64 FP32 lanes)
        double UNROLL = 4.0;          // nvcc unrolls loops about 4 times (see ISSUEWEIGHT)
        double LATALU = 4.0;          // cycles until an arithmetic result can be used
        double LATL1 = 32.0, LATL2 = 200.0, LATDRAM = 450.0;  // load latencies (cycles)
        double LATSHARED = 25.0;      // shared memory load / shuffle latency
        double LATATOMIC = 500.0;     // global atomic with a returned value
        double LATBARRIER = 20.0;     // __syncthreads
        double SMEMATOMIC = 2.75;     // cycles per serialized shared-memory atomic
        double ATOMSECTORNS = 0.37;   // L2 atomic unit: ns per 32-byte sector of a warp's atomics
        double ATOMSAMEINTNS = 0.83;  // ns per int atomic on one address (lab 5, flat image)
        double ATOMSAMEFLTNS = 2.0;   // ns per float atomicAdd on one address (lab 4)
        double LAUNCHUS = 3.0;        // kernel launch overhead (microseconds)
        double PCIEGBS = 4.7;         // host<->device copies (pageable memory, lab 7)
        double PCIEUS = 10.0;         // fixed cost of one copy
        double MEMSETUS = 3.0;        // fixed cost of cudaMemset
    };
    static GpuModel GM;

    // Library function numbers (EXECLIB cases, LIBFINIT in program.cpp).
    enum CudaLib
    {
        LATOMICADD = 80, LATOMICSUB, LATOMICMAX, LATOMICMIN, LATOMICEXCH, LATOMICCAS,
        LSYNCTHREADS = 86, LSHFLDOWN, LSHFLUP, LSHFLXOR, LSHFL,
        LMALLOC = 91, LMEMCPY, LMEMSET, LFREE, LSYNC,
        LCLOCK = 96, LSMCOUNT, LTRACE, LSAMPLE, LFMAXF = 100, LFMINF
    };

    // Statistics of one kernel launch.
    struct LaunchStats
    {
        long long BLOCKS = 0, SIMBLOCKS = 0, WARPS = 0;
        double ISSUE = 0;            // weighted warp instructions (simulated blocks)
        long long THREADINSTR = 0;   // C* instructions executed by all threads
        long long WARPSTEPS = 0, DIVERGENT = 0;
        long long GLDREQ = 0, GSTREQ = 0, GLDSECT = 0, GSTSECT = 0;
        long long L1HIT = 0, L2HIT = 0, L2MISS = 0;
        long long L2STORES = 0;               // L2 store transactions (a partial sector costs more)
        double DRAMBYTES = 0;                 // DRAM traffic of the simulated blocks
        long long SHREQ = 0, SHWAVES = 0;     // shared memory requests and wavefronts (conflicts)
        long long GATOM = 0, GATOMSECT = 0, SATOM = 0;
        long long BARRIERS = 0;
        double TSM = 0, TDRAM = 0, TL2 = 0, TATOM = 0, MS = 0;   // times (ms)
        double TISSUE = 0, TSHARED = 0, TL1 = 0, TLAT = 0;      // parts of TSM, on the busiest SM (ms)
        const char *BOUND = "";
    };

    // Least recently used cache of 32-byte sectors.
    struct SectorCache
    {
        size_t CAP = 0;
        std::list<long long> LRU;
        std::unordered_map<long long, std::list<long long>::iterator> WHERE;
        // Look the sector up; true on a hit.  A miss brings the sector in.
        bool ACCESS(long long sector)
        {
            auto it = WHERE.find(sector);
            if (it != WHERE.end())
            {
                LRU.splice(LRU.begin(), LRU, it->second);
                return true;
            }
            LRU.push_front(sector);
            WHERE[sector] = LRU.begin();
            if (LRU.size() > CAP)
            {
                WHERE.erase(LRU.back());
                LRU.pop_back();
            }
            return false;
        }
        void CLEAR() { LRU.clear(); WHERE.clear(); }
    };

    // One GPU thread: a C* process descriptor plus its CUDA coordinates.
    struct GpuThread
    {
        PROCESSDESCRIPTOR PD;
        int TX = 0, TY = 0, TZ = 0;
        int FRAME = 0;       // base of its kernel frame
        bool DONE = false;   // returned from the kernel
        bool BARRIER = false;   // waiting in __syncthreads
        // its cout output not yet written (an unfinished line) and its own setw/setprecision
        // and line length, which the threads of a warp must not share
        std::string OUT;
        int COUTWIDTH = -1, COUTPREC = -1, CHRCNT = 0;
    };
    // One warp: 32 consecutive threads of a block, with its own simulated clock (cycles).
    struct GpuWarp
    {
        int FIRST = 0, COUNT = 0;
        double TIME = 0;          // cycles from the block's start to the warp's last issue
        double READY[64] = {0};   // cycle when the value in a stack slot (T - B) is available
    };
    // Per-SM sums over the blocks run on it.
    struct SmLoad
    {
        double ISSUE = 0, SHWAVES = 0, L1LINES = 0;
        std::vector<double> CRIT;   // critical path (cycles) of each of its blocks, in order
    };

    // The state of the simulated GPU during a run.
    struct GpuState
    {
        double CLOCKMS = 0;      // the GPU timeline: kernels, copies and memsets so far (ms)
        long long LAUNCHES = 0;
        double KERNELMS = 0, COPYMS = 0, COPYBYTES = 0;
        bool TRACE = false;      // print one line per launch
        int SAMPLE = 0;          // simulate at most this many blocks per launch (0: all)
        bool SHAPENOTE = false;  // the note on ARCHITECTURE GPU and 1-D launches was shown
        bool USEDYZ = false;     // the kernel being run read threadIdx or blockIdx .y or .z
        // during a launch
        GpuThread *CUR = nullptr;
        int BIX = 0, BIY = 0, BIZ = 0, BDX = 1, BDY = 1, BDZ = 1, GDX = 1, GDY = 1, GDZ = 1;
        int SHBASE = 0, SHWORDS = 0;
        std::vector<char> SHTOUCH;   // shared words the kernel used (its shared memory per block)
        int SHUSED = 0;
        int SMNUM = 0;           // SM of the block being run
        LaunchStats ST;
        std::vector<SectorCache> L1;
        SectorCache L2;
        std::unordered_map<long long, unsigned char> WRITTEN;   // global sectors written: words mask
        std::unordered_set<long long> FETCHED;            // 64-byte DRAM chunks read into L2
        std::unordered_map<int, double> ATOMNS;           // ns of same-address atomics per address
        std::vector<unsigned char> REGION;                // 0 global, 1 thread-local, 2 shared
        std::vector<std::pair<int, int>> MARKED;          // REGION ranges to clear afterwards
        std::unordered_map<int, int> ALLOCS;              // cudaMalloc: aligned address -> block start
    };
    static GpuState G;

    enum Region { RGLOBAL = 0, RLOCAL = 1, RSHARED = 2 };

    static void MARK(int start, int len, unsigned char kind)
    {
        if (G.REGION.empty())
            G.REGION.assign(STMAX + 1, 0);
        if (start < 0 || len <= 0 || start + len > STMAX + 1)
            return;
        std::fill(G.REGION.begin() + start, G.REGION.begin() + start + len, kind);
        G.MARKED.emplace_back(start, len);
    }
    static int REGIONOF(int a)
    {
        return (a >= 0 && a <= STMAX) ? G.REGION[a] : RLOCAL;
    }

    // Halt the program with a CUDA error, saying why.
    static void CUDAERROR(InterpLocal *il, const char *why)
    {
        fprintf(STDOUT, "\nCUDA error: %s\n", why);
        il->PS = InterpLocal::PS::CUDACHK;
    }

    // Called at the start of every run (runtime.cpp): an idle GPU with its clock at 0.
    void GPURESET(InterpLocal *il)
    {
        G.CLOCKMS = 0;
        G.LAUNCHES = 0;
        G.KERNELMS = G.COPYMS = G.COPYBYTES = 0;
        G.TRACE = false;
        G.SAMPLE = 0;
        G.SHAPENOTE = false;
        G.ALLOCS.clear();
        il->GPURUN = false;
    }
    // At the end of a run (runtime.cpp): a summary, if the program used the GPU.
    void GPUREPORT(InterpLocal *il, FILE *out)
    {
        if (G.LAUNCHES == 0 && G.COPYBYTES == 0)
            return;
        fprintf(out, "SIMULATED GPU (Tesla T4 model): %lld KERNEL LAUNCH%s, KERNEL TIME %.4f ms\n",
                G.LAUNCHES, G.LAUNCHES == 1 ? "" : "ES", G.KERNELMS);
        fprintf(out, "  HOST<->DEVICE COPIES: %.0f BYTES IN %.4f ms; GPU TIMELINE %.4f ms\n",
                G.COPYBYTES, G.COPYMS, G.CLOCKMS);
    }

    // ------------------------------------------------------------------------------
    // Instruction costs.  C* compiles to a stack machine, so many C* instructions only
    // move operands that a GPU keeps in registers; they cost nothing.  The weights
    // approximate the number of real (SASS) GPU instructions.
    //
    // Loops: nvcc unrolls loops (fully when the trip count is a constant, else about 4
    // times).  The loop test, the jumps, the counter increment and the address arithmetic
    // of an unrolled loop are then shared by GM.UNROLL iterations, and the loads of those
    // iterations are issued together, so their latencies overlap (WARPSTEP).  INLOOP marks
    // the instructions between a backward jump and its target.
    // ------------------------------------------------------------------------------
    static std::vector<char> INLOOP;

    static void MARKLOOPS()
    {
        INLOOP.assign(CMAX + 1, 0);
        for (int pc = 0; pc <= CMAX; pc++)
            if (CODE[pc].F == 10 && CODE[pc].Y > 0 && CODE[pc].Y < pc)
                for (int q = CODE[pc].Y; q <= pc; q++)
                    INLOOP[q] = 1;
    }

    static double ISSUEWEIGHT(int pc, const ORDER &ir, bool memory)
    {
        bool loop = pc >= 0 && pc < (int)INLOOP.size() && INLOOP[pc];
        double amortized = loop ? 1.0 / GM.UNROLL : 1.0;   // loop overhead per iteration
        switch (ir.F)
        {
            case 0: case 24: case 87: case 73: case 120: case 6: case 111: case 20:
            case 3: case 18: case 19: case 32: case 33: case 106: case 107: case 89: case 90:
                return 0.0;                 // operands, calls (inlined), bookkeeping
            case 1: case 14: case 34: case 22: case 38: case 91: case 23:
                return memory ? 1.0 : 0.0;  // load/store; a local variable is a register
            case 108: case 109:
                return memory ? 1.0 : amortized;   // ++/--: a loop counter in an unrolled loop
            case 10:
                return 0.25 * amortized;    // unconditional jump
            case 11: case 116: case 117:
                return 0.5 * amortized;     // branch, merged with the compare
            case 45: case 46: case 47: case 48: case 49: case 50:
                // a compare that feeds a branch: the loop test of an unrolled loop
                return (pc + 1 <= CMAX && CODE[pc + 1].F == 11) ? amortized : 1.0;
            case 52: case 53:
                // a + b * c: the multiply and the add are one fused multiply-add (FFMA)
                return (pc > 0 && CODE[pc - 1].F == 57) ? 0.0 : 1.0;
            case 58: case 59:
                // integer division / remainder: by a constant (pushed by the instruction just
                // before) a compiler uses a shift or a multiplication; else ~12 instructions
                if (pc > 0 && CODE[pc - 1].F == 24)
                {
                    int d = CODE[pc - 1].Y;
                    return (d > 0 && (d & (d - 1)) == 0) ? 1.0 : 3.0;
                }
                return 12.0;
            case 88:
                return 8.0;                 // float division
            case 21: case 110:
                return 0.5 * amortized;     // address arithmetic (IMAD, folded or strength-reduced)
            default:
                return 1.0;                 // arithmetic, compare, conversion, ...
        }
    }

    // A memory access of one thread in a warp instruction.
    struct Access
    {
        int ADDR, LEN;
        bool WRITE;
    };
    // The memory words the instruction ir of thread pd reads or writes (before it runs).
    static void ACCESSES(InterpLocal *il, const ORDER &ir, PROCESSDESCRIPTOR &pd, std::vector<Access> &acc)
    {
        int T = pd.T;
        STYPE *S = il->S;
        switch (ir.F)
        {
            case 1: acc.push_back({pd.DISPLAY[ir.X] + ir.Y, 1, false}); break;
            case 14: case 34: acc.push_back({S[T], 1, false}); break;
            case 22: acc.push_back({S[T], ir.Y, false}); break;
            case 23: acc.push_back({S[T], ir.X, false}); acc.push_back({S[T - 1], ir.X, true}); break;
            case 38: case 91: acc.push_back({S[T - 1], 1, true}); break;
            case 108: case 109: acc.push_back({S[T], 1, false}); acc.push_back({S[T], 1, true}); break;
            default: break;
        }
    }

    static void L2FETCH(long long s);   // below, with the DRAM accounting

    // Note that the kernel uses shared word a: occupancy depends on the shared memory a block
    // needs, and the program's __shared__ variables may belong to several kernels.
    static void TOUCHSHARED(int a)
    {
        int k = a - G.SHBASE;
        if (k >= 0 && k < (int)G.SHTOUCH.size() && !G.SHTOUCH[k])
        {
            G.SHTOUCH[k] = 1;
            G.SHUSED++;
        }
    }
    // Blocks resident on one SM at a time: limited by threads, blocks and shared memory per SM.
    static int RESIDENT(int threadsPerBlock)
    {
        int r = std::min(GM.MAXBLOCKSSM, std::max(1, GM.MAXTHREADSSM / threadsPerBlock));
        if (G.SHUSED > 0)
            r = std::min(r, std::max(1, GM.SHAREDBYTESSM / (4 * G.SHUSED)));
        return r;
    }
    // Number of different 128-byte lines (4 sectors) in a sorted list of sectors.
    static double LINES(const std::vector<long long> &sect)
    {
        double n = 0;
        long long last = -1;
        for (long long s : sect)
            if (s / 4 != last)
            {
                n += 1;
                last = s / 4;
            }
        return n;
    }
    // Account for the memory accesses of one warp instruction (all its active threads):
    // coalescing into sectors, caches, bank conflicts.  Returns the latency (cycles) until a
    // loaded value is available, 0 if the instruction loads nothing from memory.
    static double WARPMEMORY(const std::vector<Access> &acc, SmLoad &sm, bool &memory)
    {
        static std::vector<long long> rsect, wsect;
        static std::vector<int> shaddr;
        rsect.clear(); wsect.clear(); shaddr.clear();
        bool shread = false;
        for (const Access &a : acc)
        {
            for (int w = 0; w < a.LEN; w++)
            {
                int addr = a.ADDR + w;
                int r = REGIONOF(addr);
                if (r == RGLOBAL)
                {
                    if (a.WRITE)
                        wsect.push_back(addr);      // word addresses; sectors below
                    else
                        rsect.push_back(addr / 8);  // 8 words = 32 bytes = one sector
                }
                else if (r == RSHARED)
                {
                    shaddr.push_back(addr - G.SHBASE);
                    TOUCHSHARED(addr);
                    if (!a.WRITE)
                        shread = true;
                }
            }
        }
        double lat = 0;
        memory = !rsect.empty() || !wsect.empty() || !shaddr.empty();
        if (!rsect.empty())
        {
            std::sort(rsect.begin(), rsect.end());
            rsect.erase(std::unique(rsect.begin(), rsect.end()), rsect.end());
            G.ST.GLDREQ++;
            G.ST.GLDSECT += (long long)rsect.size();
            sm.L1LINES += LINES(rsect);
            for (long long s : rsect)
            {
                if (G.L1[G.SMNUM].ACCESS(s))
                {
                    G.ST.L1HIT++;
                    lat = std::max(lat, GM.LATL1);
                }
                else if (G.L2.ACCESS(s))
                {
                    G.ST.L2HIT++;
                    lat = std::max(lat, GM.LATL2);
                }
                else
                {
                    L2FETCH(s);
                    lat = std::max(lat, GM.LATDRAM);
                }
            }
        }
        if (!wsect.empty())
        {
            // stores go to L2 (write-back); a sector this request only partly writes costs
            // L2 three transactions instead of one (it is merged with the old contents)
            std::sort(wsect.begin(), wsect.end());
            wsect.erase(std::unique(wsect.begin(), wsect.end()), wsect.end());
            static std::vector<long long> sect;
            sect.clear();
            G.ST.GSTREQ++;
            size_t i = 0;
            while (i < wsect.size())
            {
                long long s = wsect[i] / 8;
                unsigned char mask = 0;
                for (; i < wsect.size() && wsect[i] / 8 == s; i++)
                    mask |= (unsigned char)(1u << (wsect[i] % 8));
                sect.push_back(s);
                G.ST.L2STORES += (mask == 0xFF) ? 1 : 3;
                G.L2.ACCESS(s);
                G.WRITTEN[s] |= mask;
            }
            G.ST.GSTSECT += (long long)sect.size();
            sm.L1LINES += LINES(sect);
        }
        if (!shaddr.empty())
        {
            // 32 banks of 4 bytes: a warp request takes as many wavefronts as the largest
            // number of different words that fall in one bank (the same word is broadcast).
            int perbank[32] = {0};
            std::sort(shaddr.begin(), shaddr.end());
            shaddr.erase(std::unique(shaddr.begin(), shaddr.end()), shaddr.end());
            int waves = 1;
            for (int a : shaddr)
                waves = std::max(waves, ++perbank[((a % 32) + 32) % 32]);
            G.ST.SHREQ++;
            G.ST.SHWAVES += waves;
            sm.SHWAVES += waves;
            if (shread)
                lat = std::max(lat, GM.LATSHARED + 2.0 * (waves - 1));
        }
        return lat;
    }

    // An L2 miss on sector s: DRAM delivers 64 bytes, s and its neighbour, into L2.
    static void L2FETCH(long long s)
    {
        G.ST.L2MISS++;
        G.ST.DRAMBYTES += 64.0;
        G.L2.ACCESS(s ^ 1);
        G.FETCHED.insert(s / 2);
    }
    // The DRAM writes at the end of a launch: every written 64-byte chunk; a chunk not fully
    // written and not read before must first be read (read-modify-write).
    static double DRAMWRITES()
    {
        std::unordered_map<long long, unsigned> chunks;   // chunk -> mask of its 16 words
        for (auto &kv : G.WRITTEN)
            chunks[kv.first / 2] |= (unsigned)kv.second << (8 * (kv.first % 2));
        double bytes = 0;
        for (auto &kv : chunks)
        {
            bytes += 64.0;
            if (kv.second != 0xFFFFu && G.FETCHED.count(kv.first) == 0)
                bytes += 64.0;
        }
        return bytes;
    }
    // Atomic operations of one warp instruction: target addresses of the active threads.
    static double WARPATOMICS(InterpLocal *il, const std::vector<int> &addrs, bool isfloat, SmLoad &sm)
    {
        std::vector<int> g, s;
        for (int a : addrs)
            (REGIONOF(a) == RSHARED ? s : g).push_back(a);
        double lat = 0;
        if (!g.empty())
        {
            std::vector<long long> sect;
            for (int a : g)
            {
                sect.push_back(a / 8);
                G.ATOMNS[a] += isfloat ? GM.ATOMSAMEFLTNS : GM.ATOMSAMEINTNS;
            }
            std::sort(sect.begin(), sect.end());
            sect.erase(std::unique(sect.begin(), sect.end()), sect.end());
            G.ST.GATOM += (long long)g.size();
            G.ST.GATOMSECT += (long long)sect.size();
            for (long long x : sect)
                if (!G.L2.ACCESS(x))
                    L2FETCH(x);   // the updated sector stays in L2 and is written back later
            for (int a : g)
                G.WRITTEN[a / 8] |= (unsigned char)(1u << (a % 8));
            lat = GM.LATATOMIC;
        }
        if (!s.empty())
        {
            // shared atomics: serialized per address, and per bank as for loads
            std::unordered_map<int, int> same;
            int perbank[32] = {0}, waves = 1;
            for (int a : s)
            {
                waves = std::max(waves, ++same[a]);
                TOUCHSHARED(a);
            }
            for (auto &kv : same)
                waves = std::max(waves, ++perbank[(((kv.first - G.SHBASE) % 32) + 32) % 32]);
            G.ST.SATOM += (long long)s.size();
            G.ST.SHREQ++;
            G.ST.SHWAVES += waves;
            sm.SHWAVES += waves * GM.SMEMATOMIC;
            lat = std::max(lat, GM.LATSHARED + GM.SMEMATOMIC * waves);
        }
        return lat;
    }

    // The value of a CUDA atomic operation; used by the threads of a kernel and by the host.
    // Stack: address, [compare,] value, type flag (pushed by the compiler: 1 float, 0 int).
    static void ATOMICOP(InterpLocal *il, PROCPNT pd, int id)
    {
        int nargs = (id == LATOMICCAS) ? 4 : 3;
        int base = pd->T - nargs + 1;
        int a = il->S[base];
        int flag = il->S[pd->T];
        auto val = [&](int k) { return il->S[k] == RTAG ? il->RS[k] : (double)il->S[k]; };
        if (a <= 0 || a > STMAX)
        {
            il->PS = InterpLocal::PS::REFCHK;
            return;
        }
        double v = val(pd->T - 1);
        double old = val(a);
        bool flt = (flag == 1) || (flag != 0 && il->S[a] == RTAG);
        double nw = old;
        switch (id)
        {
            case LATOMICADD: nw = old + v; break;
            case LATOMICSUB: nw = old - v; break;
            case LATOMICMAX: nw = std::max(old, v); break;
            case LATOMICMIN: nw = std::min(old, v); break;
            case LATOMICEXCH: nw = v; break;
            case LATOMICCAS: nw = (old == val(base + 1)) ? v : old; break;
            default: break;
        }
        if (flt)
        {
            il->S[a] = RTAG;
            il->RS[a] = (float)nw;          // a GPU float has single precision
        }
        else
            il->S[a] = (int)(long long)nw;
        pd->T = base;
        il->S[base] = RTAG;
        il->RS[base] = old;
    }

    // ------------------------------------------------------------------------------
    // Running one warp step and one block.
    // ------------------------------------------------------------------------------
    static const char *CUDANAME(int id)
    {
        switch (id)
        {
            case LSYNCTHREADS: return "__syncthreads";
            case LSHFLDOWN: return "__shfl_down_sync";
            case LSHFLUP: return "__shfl_up_sync";
            case LSHFLXOR: return "__shfl_xor_sync";
            case LSHFL: return "__shfl_sync";
            default: return "a CUDA runtime function";
        }
    }

    // Execute one step of warp w: the threads at the smallest PC execute its instruction.
    // Returns false when the warp has no thread that can run (all ended or at a barrier).
    // Write the complete lines of a thread's cout output (all of it when `all`).
    static void FLUSHOUT(GpuThread &g, bool all)
    {
        size_t n = all ? g.OUT.size() : g.OUT.rfind('\n');
        if (n == std::string::npos)
            return;
        if (!all)
            n++;                          // up to and including the last newline
        if (n == 0)
            return;
        fwrite(g.OUT.data(), 1, n, OUTPUTFILE ? OUTP : STDOUT);
        g.OUT.erase(0, n);
    }
    // True for the cout instructions (op_io.cpp), which write into the thread's buffer.
    static bool COUTOP(int f)
    {
        return f == 28 || f == 29 || f == 30 || f == 37 || f == 63;
    }

    // The threads of a warp share one program counter on a real GPU.  Here each thread has its own
    // PC, and the step runs the threads whose PC is the smallest; the others wait.  So a branch that
    // splits the warp ("divergence") costs one step for each side, and the sides join again at the
    // first common instruction, as the hardware does.
    static bool WARPSTEP(InterpLocal *il, std::vector<GpuThread> &th, GpuWarp &w, SmLoad &sm, double &issue)
    {
        static std::vector<int> act;
        static std::vector<Access> acc;
        static std::vector<int> atomaddr;
        int minpc = INT_MAX, runnable = 0;
        for (int k = w.FIRST; k < w.FIRST + w.COUNT; k++)
            if (!th[k].DONE && !th[k].BARRIER)
            {
                runnable++;
                minpc = std::min(minpc, th[k].PD.PC);
            }
        if (runnable == 0)
            return false;
        act.clear();
        for (int k = w.FIRST; k < w.FIRST + w.COUNT; k++)
            if (!th[k].DONE && !th[k].BARRIER && th[k].PD.PC == minpc)
                act.push_back(k);
        ORDER ir = CODE[minpc];
        G.ST.WARPSTEPS++;
        if ((int)act.size() < runnable)
            G.ST.DIVERGENT++;
        G.ST.THREADINSTR += (long long)act.size();
        PROCESSDESCRIPTOR &p0 = th[act[0]].PD;
        int B0 = p0.B, TB = p0.T;
        double start = w.TIME;

        // end of the kernel: return from the kernel's own frame
        if ((ir.F == 32 || ir.F == 33) && p0.B == th[act[0]].FRAME)
        {
            for (int k : act)
            {
                th[k].DONE = true;
                FLUSHOUT(th[k], true);    // a last line without endl
            }
            return true;
        }
        // CUDA library functions that involve the whole warp or block
        if (ir.F == 19 && TAB[ir.X].ADR < 0)
        {
            int id = -TAB[ir.X].ADR;
            if (id == LSYNCTHREADS)
            {
                for (int k : act)
                {
                    th[k].PD.PC++;
                    th[k].BARRIER = true;
                }
                issue += 1;
                w.TIME += 1;
                return true;
            }
            if (id >= LSHFLDOWN && id <= LSHFL)
            {
                // __shfl_*_sync(mask, v, delta or lane): every thread gets v of another lane
                double vals[32];
                bool isf[32], here[32] = {false};
                int got[32];
                for (int k : act)
                {
                    int lane = k - w.FIRST, t = th[k].PD.T;
                    here[lane] = true;
                    isf[lane] = il->S[t - 1] == RTAG;
                    vals[lane] = isf[lane] ? il->RS[t - 1] : il->S[t - 1];
                }
                for (int k : act)
                {
                    int lane = k - w.FIRST, d = il->S[th[k].PD.T], src = lane;
                    switch (id)
                    {
                        case LSHFLDOWN: src = lane + d; break;
                        case LSHFLUP: src = lane - d; break;
                        case LSHFLXOR: src = lane ^ d; break;
                        default: src = d % 32; break;
                    }
                    got[lane] = (src >= 0 && src < 32 && here[src]) ? src : lane;
                }
                for (int k : act)
                {
                    int lane = k - w.FIRST, src = got[lane];
                    PROCESSDESCRIPTOR &p = th[k].PD;
                    p.T -= 2;
                    if (isf[src])
                    {
                        il->S[p.T] = RTAG;
                        il->RS[p.T] = vals[src];
                    }
                    else
                        il->S[p.T] = (int)vals[src];
                    p.PC++;
                }
                issue += 1;
                double t = w.TIME;
                for (int s = p0.T; s <= TB; s++)
                    t = std::max(t, w.READY[(s - B0) & 63]);
                w.TIME = t + 1;
                w.READY[(p0.T - B0) & 63] = w.TIME + GM.LATSHARED;
                return true;
            }
        }
        // memory accesses of the active threads, before they happen
        acc.clear();
        atomaddr.clear();
        bool atomic = false, atomfloat = false;
        if (ir.F == 19 && TAB[ir.X].ADR <= -LATOMICADD && TAB[ir.X].ADR >= -LATOMICCAS)
        {
            int nargs = (-TAB[ir.X].ADR == LATOMICCAS) ? 4 : 3;
            atomic = true;
            for (int k : act)
            {
                int a = il->S[th[k].PD.T - nargs + 1];
                atomaddr.push_back(a);
                if (il->S[th[k].PD.T] == 1 || (a > 0 && a <= STMAX && il->S[a] == RTAG))
                    atomfloat = true;
            }
        }
        else
            for (int k : act)
                ACCESSES(il, ir, th[k].PD, acc);

        // execute the instruction in every active thread
        ExLocal el = {};
        for (int k : act)
        {
            PROCPNT cp = &th[k].PD;
            G.CUR = &th[k];
            il->CURPR = cp;
            el.IR = ir;
            cp->PC++;
            if (COUTOP(ir.F))
            {
                GpuThread &g = th[k];
                il->COUTWIDTH = g.COUTWIDTH;
                il->COUTPREC = g.COUTPREC;
                il->CHRCNT = g.CHRCNT;
                GPUOUT = &g.OUT;
                OPCODE_TABLE[ir.F](il, el, cp);
                GPUOUT = nullptr;
                g.COUTWIDTH = il->COUTWIDTH;
                g.COUTPREC = il->COUTPREC;
                g.CHRCNT = il->CHRCNT;
                FLUSHOUT(g, false);
            }
            else
                OPCODE_TABLE[ir.F](il, el, cp);
            if (ir.F == 18 && il->PS == InterpLocal::PS::RUN)
            {
                int fb = cp->T - BASESIZE + 1;   // a device function's frame: thread-local
                MARK(fb, il->S[fb + 3] + 1, RLOCAL);
            }
            if (il->PS != InterpLocal::PS::RUN)
            {
                if (il->PS != InterpLocal::PS::CUDACHK)
                    fprintf(STDOUT, "\nCUDA: run-time error at line %d in thread (%d,%d,%d) of block (%d,%d,%d)\n",
                            GETLNUM(minpc), th[k].TX, th[k].TY, th[k].TZ, G.BIX, G.BIY, G.BIZ);
                return false;
            }
        }

        // time: wait for the operands, issue, and note when the result is ready
        bool memory = false;
        double lat = atomic ? WARPATOMICS(il, atomaddr, atomfloat, sm) : WARPMEMORY(acc, sm, memory);
        double wgt = atomic ? 1.0 : ISSUEWEIGHT(minpc, ir, memory);
        if (ir.F == 19 && TAB[ir.X].ADR < 0 && !atomic)
            wgt = 4.0;                       // math library function
        issue += wgt;
        double t = start;
        int TA = p0.T;
        if (p0.B == B0 && TA <= TB)
            for (int s = TA; s <= TB; s++)
                t = std::max(t, w.READY[(s - B0) & 63]);
        w.TIME = t + (wgt > 0 ? 1.0 : 0.0);
        if (p0.B == B0 && TA >= B0)
        {
            double ready = w.TIME;
            if (lat > 0 && minpc < (int)INLOOP.size() && INLOOP[minpc])
                ready += lat / GM.UNROLL;   // the loads of GM.UNROLL iterations overlap
            else if (lat > 0)
                ready += lat;
            else if (wgt > 0)
                ready += GM.LATALU;
            w.READY[(TA - B0) & 63] = ready;
        }
        return true;
    }

    // Run one thread block until all its threads have returned.  Returns false on an error.
    static bool RUNBLOCK(InterpLocal *il, std::vector<GpuThread> &th, SmLoad &sm)
    {
        int n = (int)th.size();
        int nw = (n + GM.WARP - 1) / GM.WARP;
        std::vector<GpuWarp> warps(nw);
        double issue = 0;
        for (int w = 0; w < nw; w++)
        {
            warps[w].FIRST = w * GM.WARP;
            warps[w].COUNT = std::min(GM.WARP, n - w * GM.WARP);
        }
        G.ST.WARPS += nw;
        while (true)
        {
            for (GpuWarp &w : warps)
            {
                while (WARPSTEP(il, th, w, sm, issue))
                    ;
                if (il->PS != InterpLocal::PS::RUN)
                    return false;
            }
            // every thread has ended or waits at __syncthreads
            int waiting = 0;
            for (GpuThread &g : th)
                if (g.BARRIER)
                    waiting++;
            if (waiting == 0)
                break;
            double t = 0;
            for (GpuWarp &w : warps)
                t = std::max(t, w.TIME);
            for (GpuWarp &w : warps)
                w.TIME = t + GM.LATBARRIER;
            for (GpuThread &g : th)
                g.BARRIER = false;
            G.ST.BARRIERS++;
        }
        double crit = 0;
        for (GpuWarp &w : warps)
            crit = std::max(crit, w.TIME);
        sm.ISSUE += issue;
        sm.CRIT.push_back(crit);
        G.ST.ISSUE += issue;
        return true;
    }

    // The modelled time of the kernel from the statistics of the simulated blocks.
    static void KERNELTIME(std::vector<SmLoad> &sms, int threadsPerBlock)
    {
        LaunchStats &st = G.ST;
        double scale = (st.SIMBLOCKS > 0) ? (double)st.BLOCKS / (double)st.SIMBLOCKS : 1.0;
        // blocks resident on one SM at a time
        int resident = RESIDENT(threadsPerBlock);
        double worst = 0, cyc = GM.GHZ * 1e6 / scale;   // cycles per ms of the whole launch
        for (SmLoad &sm : sms)
        {
            // throughput: instruction issue and shared-memory wavefronts share the SM's
            // pipelines; the load/store unit handles one 128-byte line per L1LINECYCLES
            double through = std::max(sm.ISSUE / GM.ISSUE + sm.SHWAVES, sm.L1LINES * GM.L1LINECYCLES);
            // latency: the blocks run in waves of `resident` blocks; a wave lasts as long as
            // its slowest warp (when there are too few warps to hide the latency)
            double lat = 0;
            for (size_t i = 0; i < sm.CRIT.size(); i += resident)
            {
                double wave = 0;
                for (size_t j = i; j < std::min(sm.CRIT.size(), i + resident); j++)
                    wave = std::max(wave, sm.CRIT[j]);
                lat += wave;
            }
            if (std::max(through, lat) > worst)
            {
                worst = std::max(through, lat);
                st.TISSUE = sm.ISSUE / GM.ISSUE / cyc;
                st.TSHARED = sm.SHWAVES / cyc;
                st.TL1 = sm.L1LINES * GM.L1LINECYCLES / cyc;
                st.TLAT = lat / cyc;
            }
        }
        // sampled launches: the SMs would run `scale` times as many blocks
        st.TSM = worst * scale / (GM.GHZ * 1e6);
        st.DRAMBYTES += DRAMWRITES();
        double dramBytes = st.DRAMBYTES * scale;
        st.TDRAM = dramBytes / (GM.DRAMGBS * 1e6);
        double l2bytes = 32.0 * (double)(st.GLDSECT - st.L1HIT + st.L2STORES + st.GATOMSECT) * scale;
        st.TL2 = l2bytes / (GM.L2GBS * 1e6);
        double chain = 0;
        for (auto &kv : G.ATOMNS)
            chain = std::max(chain, kv.second);
        st.TATOM = std::max(chain * scale, (double)st.GATOMSECT * scale * GM.ATOMSECTORNS) / 1e6;
        double body = std::max({st.TSM, st.TDRAM, st.TL2, st.TATOM});
        // the limits overlap imperfectly: a smooth maximum (power mean, p = 3) adds a little
        // of the other limits when they are close to the largest one
        double smooth = std::cbrt(st.TSM * st.TSM * st.TSM + st.TDRAM * st.TDRAM * st.TDRAM +
                                  st.TL2 * st.TL2 * st.TL2 + st.TATOM * st.TATOM * st.TATOM);
        st.BOUND = (body == st.TDRAM) ? "DRAM bandwidth" : (body == st.TATOM) ? "atomics" :
                   (body == st.TL2) ? "L2 bandwidth" : "SM (instructions/latency)";
        st.MS = GM.LAUNCHUS / 1000.0 + smooth;
    }

    static void TRACELAUNCH(const char *name)
    {
        LaunchStats &st = G.ST;
        double gld = (double)st.GLDSECT, hit1 = gld > 0 ? 100.0 * st.L1HIT / gld : 0;
        double l2acc = (double)(st.L2HIT + st.L2MISS), hit2 = l2acc > 0 ? 100.0 * st.L2HIT / l2acc : 0;
        fprintf(STDOUT, "[GPU] %s<<<(%d,%d,%d),(%d,%d,%d)>>> %.4f ms, bound by %s\n", name,
                G.GDX, G.GDY, G.GDZ, G.BDX, G.BDY, G.BDZ, st.MS, st.BOUND);
        fprintf(STDOUT, "      SM %.4f ms (issue %.4f, shared %.4f, L1 %.4f, latency %.4f), DRAM %.4f ms (%.1f KB), "
                        "L2 %.4f ms, atomics %.4f ms\n",
                st.TSM, st.TISSUE, st.TSHARED, st.TL1, st.TLAT, st.TDRAM, st.DRAMBYTES / 1024.0 *
                (st.SIMBLOCKS ? (double)st.BLOCKS / st.SIMBLOCKS : 1.0), st.TL2, st.TATOM);
        fprintf(STDOUT, "      issue slots %.0f, divergent steps %.1f%%, sectors/load %.2f, L1 hit %.0f%%, "
                        "L2 hit %.0f%%, shared waves/request %.2f, atomics %lld\n",
                st.ISSUE, st.WARPSTEPS ? 100.0 * st.DIVERGENT / st.WARPSTEPS : 0.0,
                st.GLDREQ ? (double)st.GLDSECT / st.GLDREQ : 0.0, hit1, hit2,
                st.SHREQ ? (double)st.SHWAVES / st.SHREQ : 0.0, st.GATOM + st.SATOM);
        if (st.SIMBLOCKS < st.BLOCKS)
            fprintf(STDOUT, "      sampled: %lld of %lld blocks simulated, the time is scaled to all "
                            "(the results of the other blocks are not computed)\n", st.SIMBLOCKS, st.BLOCKS);
    }

    // ------------------------------------------------------------------------------
    // Opcode 119: launch kernel TAB[X]; its frame (made by opcode 18) starts at T - Y and the
    // six launch sizes (grid x, y, z, block x, y, z) are just below the frame's caller T.
    // ------------------------------------------------------------------------------
    // Steps of a launch:
    //   1. pop the six sizes, check them against the limits of the GPU, compute the number of blocks
    //   2. run the blocks one after another, RUNBLOCK; every thread gets a copy of the kernel's frame
    //      (its parameters) and its own locals; DISPLAY[SHLEV] points at the block's shared memory
    //   3. add each block's cost to the streaming multiprocessor (SM) that would run it
    //   4. KERNELTIME turns these sums into a time in cycles and advances the GPU's timeline
    // All threads really execute, so results are exact; only the time is a model.
    static void CUDALAUNCH(InterpLocal *il, ExLocal &el, PROCPNT host)
    {
        int kidx = el.IR.X;
        MARKLOOPS();                         // the program may have been recompiled
        int H1 = host->T - el.IR.Y;
        int callerT = il->S[H1 + 7];
        int D = callerT - 5;
        int dims[6];
        for (int k = 0; k < 6; k++)
            dims[k] = il->S[D + k];
        TABREC &kt = TAB[kidx];
        BTABREC &bt = BTAB[kt.REF];
        std::string name;                 // the kernel's name as written, for the trace
        auto src = SOURCENAMES().find(std::string(kt.NAME, ALNG));
        if (src != SOURCENAMES().end())
            name = src->second;
        else
            for (int k = 0; k < ALNG && kt.NAME[k] != ' ' && kt.NAME[k] != '\0'; k++)
                name += (char)tolower(kt.NAME[k]);
        if (il->GPURUN)
        {
            CUDAERROR(il, "a kernel cannot launch another kernel in C*");
            return;
        }
        for (int k = 0; k < 6; k++)
            if (dims[k] < 1)
            {
                CUDAERROR(il, "a grid or block size is less than 1");
                return;
            }
        long long nthreads = (long long)dims[3] * dims[4] * dims[5];
        long long nblocks = (long long)dims[0] * dims[1] * dims[2];
        if (nthreads > GM.MAXTHREADSBLOCK || dims[5] > 64)
        {
            CUDAERROR(il, "too many threads per block (the T4 allows 1024, and z <= 64)");
            return;
        }
        if (4L * arch.shared_size > GM.SHAREDBYTESBLOCK)
        {
            CUDAERROR(il, "more than 48 KB of __shared__ memory per block");
            return;
        }
        int frameLen = bt.VSIZE + WORKSIZE;
        G.SHWORDS = std::max(1, arch.shared_size);
        G.SHTOUCH.assign(G.SHWORDS, 0);
        G.SHUSED = 0;
        int F = FINDFRAME(il, (int)nthreads * frameLen);
        int SH = (F >= 0) ? FINDFRAME(il, G.SHWORDS) : -1;
        if (F < 0 || SH < 0)
        {
            if (F >= 0)
                RELEASE(il, F, (int)nthreads * frameLen);
            il->PS = InterpLocal::PS::STORCHK;
            return;
        }
        G.SHBASE = SH;
        G.BDX = dims[3]; G.BDY = dims[4]; G.BDZ = dims[5];
        G.GDX = dims[0]; G.GDY = dims[1]; G.GDZ = dims[2];
        G.MARKED.clear();
        MARK(F, (int)nthreads * frameLen, RLOCAL);
        MARK(SH, G.SHWORDS, RSHARED);
        for (int a = F; a < F + (int)nthreads * frameLen; a++)
            il->SLOCATION[a] = host->PROCESSOR;
        for (int a = SH; a < SH + G.SHWORDS; a++)
            il->SLOCATION[a] = host->PROCESSOR;

        G.ST = LaunchStats();
        G.USEDYZ = false;
        G.ST.BLOCKS = nblocks;
        long long nsim = (G.SAMPLE > 0 && G.SAMPLE < nblocks) ? G.SAMPLE : nblocks;
        G.ST.SIMBLOCKS = nsim;
        G.L1.assign(GM.SMS, SectorCache());
        for (SectorCache &c : G.L1)
            c.CAP = (size_t)(GM.L1BYTES / 32);
        G.L2.CLEAR();
        G.L2.CAP = (size_t)(GM.L2BYTES / 32);
        G.WRITTEN.clear();
        G.FETCHED.clear();
        G.ATOMNS.clear();
        std::vector<SmLoad> sms(GM.SMS);
        std::vector<GpuThread> th((size_t)nthreads);
        il->GPURUN = true;
        bool ok = true;
        // the host's cout state; each thread starts with a copy and the host gets it back
        int hostWidth = il->COUTWIDTH, hostPrec = il->COUTPREC, hostChr = il->CHRCNT;
        for (long long b = 0; b < nsim && ok; b++)
        {
            G.BIX = (int)(b % dims[0]);
            G.BIY = (int)((b / dims[0]) % dims[1]);
            G.BIZ = (int)(b / ((long long)dims[0] * dims[1]));
            G.SMNUM = (int)(b % GM.SMS);
            for (int a = SH; a < SH + G.SHWORDS; a++)
            {
                il->S[a] = 0;
                il->RS[a] = 0.0;
            }
            for (int t = 0; t < (int)nthreads; t++)
            {
                GpuThread &g = th[t];
                g.PD = PROCESSDESCRIPTOR();
                PROCESSDESCRIPTOR &p = g.PD;
                int fb = F + t * frameLen;
                g.FRAME = fb;
                g.TX = t % dims[3];
                g.TY = (t / dims[3]) % dims[4];
                g.TZ = t / (dims[3] * dims[4]);
                g.DONE = g.BARRIER = false;
                g.OUT.clear();
                g.COUTWIDTH = hostWidth;
                g.COUTPREC = hostPrec;
                g.CHRCNT = hostChr;
                for (int a = 0; a < bt.PSIZE; a++)
                {
                    il->S[fb + a] = il->S[H1 + a];
                    il->RS[fb + a] = il->RS[H1 + a];
                }
                for (int a = bt.PSIZE; a < frameLen; a++)
                {
                    il->S[fb + a] = 0;
                    il->RS[fb + a] = 0.0;
                }
                il->S[fb] = 0;
                il->S[fb + 1] = -1;            // no return address: the end of the kernel
                il->S[fb + 3] = 0;
                il->S[fb + 4] = kidx;
                il->S[fb + 5] = 1;
                il->S[fb + 6] = frameLen;
                il->S[fb + 7] = 0;
                p.B = fb;
                p.BASE = fb;
                p.T = fb + bt.VSIZE - 1;
                p.STACKSIZE = fb + frameLen - 1;
                for (int l = 0; l <= LMAX; l++)
                    p.DISPLAY[l] = host->DISPLAY[l];
                p.DISPLAY[kt.LEV + 1] = fb;
                for (int l = kt.LEV + 2; l <= LMAX; l++)
                    p.DISPLAY[l] = -1;
                p.DISPLAY[SHLEV] = SH;
                p.PC = kt.ADR;
                p.PROCESSOR = host->PROCESSOR;
                p.ALTPROC = -1;
                p.PID = host->PID;
                p.STATE = PROCESSDESCRIPTOR::STATE::RUNNING;
                p.SEQON = false;
                p.TIME = host->TIME;
                p.PARENT = host;
            }
            ok = RUNBLOCK(il, th, sms[G.SMNUM]);
            if (b == 0 && nsim < nblocks)
            {
                // sampling: whole waves of blocks on every SM, so that the waves are modelled
                long long wave = (long long)GM.SMS * RESIDENT((int)nthreads);
                nsim = std::min(nblocks, (nsim + wave - 1) / wave * wave);
                G.ST.SIMBLOCKS = nsim;
            }
        }
        il->GPURUN = false;
        G.CUR = nullptr;
        for (GpuThread &g : th)           // after a run-time error: what the threads wrote
            FLUSHOUT(g, true);
        il->COUTWIDTH = hostWidth;
        il->COUTPREC = hostPrec;
        il->CHRCNT = hostChr;
        il->CURPR = host;
        for (auto &m : G.MARKED)
            std::fill(G.REGION.begin() + m.first, G.REGION.begin() + m.first + m.second, (unsigned char)RGLOBAL);
        G.MARKED.clear();
        RELEASE(il, SH, G.SHWORDS);
        RELEASE(il, F, (int)nthreads * frameLen);
        if (!ok)
            return;
        // Programs written for Dan Evans' simulator give blocks and grids a 2-D shape with
        // ARCHITECTURE GPU(blocks, grid columns, threads, block columns) and launch with ints.
        // CUDA (and this simulator) makes such a launch 1-D, so when the kernel read a .y or
        // .z index (which is then 0), say once how to write the launch.
        bool shaped = (arch.gpu_size[3] > 1 && arch.gpu_size[3] < arch.gpu_size[2]) ||
                      (arch.gpu_size[1] > 1 && arch.gpu_size[1] < arch.gpu_size[0]);
        if (shaped && G.USEDYZ && !G.SHAPENOTE && dims[1] == 1 && dims[2] == 1 && dims[4] == 1 && dims[5] == 1)
        {
            G.SHAPENOTE = true;
            fprintf(STDOUT, "\nCUDA NOTE: %s<<<%d, %d>>> ran 1-D blocks, as in CUDA, so threadIdx.y = blockIdx.y = 0; "
                            "ARCHITECTURE GPU(%d, %d, %d, %d) does not shape launches here.\n"
                            "  For 2-D blocks launch with dim3, e.g. %s<<<dim3(%d, %d), dim3(%d, %d)>>>(...).\n",
                    name.c_str(), dims[0], dims[3], arch.gpu_size[0], arch.gpu_size[1], arch.gpu_size[2],
                    arch.gpu_size[3], name.c_str(), std::max(1, arch.gpu_size[1]),
                    arch.gpu_size[0] / std::max(1, arch.gpu_size[1]), std::max(1, arch.gpu_size[3]),
                    arch.gpu_size[2] / std::max(1, arch.gpu_size[3]));
        }
        KERNELTIME(sms, (int)nthreads);
        G.LAUNCHES++;
        G.KERNELMS += G.ST.MS;
        G.CLOCKMS += G.ST.MS;
        if (G.TRACE)
            TRACELAUNCH(name.c_str());
        // back on the host: drop the kernel's frame and the six launch sizes
        int LIMIT = il->S[H1];
        RELEASE(il, H1, il->S[H1 + 3] + 1);
        host->T = callerT - 6;
        if (LIMIT > 0)
            host->STACKSIZE = LIMIT;
    }

    // Opcodes 119 (kernel launch) and 120 (push threadIdx.x ... gridDim.z: Y = 3 * which + axis).
    void op_cuda(InterpLocal *il, ExLocal &el, PROCPNT &CURPR)
    {
        switch (el.IR.F)
        {
            // op 119 launch: kernel<<<grid, block>>>(...): run kernel TAB[X] on the simulated GPU.
            case 119:
                CUDALAUNCH(il, el, CURPR);
                break;
            // op 120 cudaidx: Push threadIdx (Y = 0, 1, 2 for .x .y .z), blockIdx (3-5), blockDim (6-8) or gridDim (9-11) of the GPU thread that executes it.
            case 120:
            {
                if (!il->GPURUN || G.CUR == nullptr)
                {
                    CUDAERROR(il, "threadIdx, blockIdx, blockDim and gridDim exist only in a kernel");
                    break;
                }
                int v = 0, axis = el.IR.Y % 3;
                if (axis != 0 && el.IR.Y / 3 <= 1)
                    G.USEDYZ = true;      // threadIdx or blockIdx .y/.z (for the note in CUDALAUNCH)
                switch (el.IR.Y / 3)
                {
                    case 0: v = (axis == 0) ? G.CUR->TX : (axis == 1) ? G.CUR->TY : G.CUR->TZ; break;
                    case 1: v = (axis == 0) ? G.BIX : (axis == 1) ? G.BIY : G.BIZ; break;
                    case 2: v = (axis == 0) ? G.BDX : (axis == 1) ? G.BDY : G.BDZ; break;
                    default: v = (axis == 0) ? G.GDX : (axis == 1) ? G.GDY : G.GDZ; break;
                }
                CURPR->T++;
                if (CURPR->T > CURPR->STACKSIZE)
                {
                    il->PS = InterpLocal::PS::STKCHK;
                    break;
                }
                il->S[CURPR->T] = v;
                break;
            }
            default:
                break;
        }
    }

    // The CUDA library functions (cuda.h), called from EXECLIB.
    void EXECCUDA(InterpLocal *il, ExLocal *el, PROCPNT CURPR, int ID)
    {
        STYPE *S = il->S;
        RSTYPE *RS = il->RS;
        int T = CURPR->T;
        auto fval = [&](int k) { return S[k] == RTAG ? RS[k] : (double)S[k]; };
        auto pushf = [&](int k, double v) { S[k] = RTAG; RS[k] = v; };
        switch (ID)
        {
            case LATOMICADD: case LATOMICSUB: case LATOMICMAX: case LATOMICMIN:
            case LATOMICEXCH: case LATOMICCAS:
                ATOMICOP(il, CURPR, ID);
                break;
            case LSYNCTHREADS: case LSHFLDOWN: case LSHFLUP: case LSHFLXOR: case LSHFL:
            {
                std::string why = std::string(CUDANAME(ID)) + " can only be called in a kernel";
                CUDAERROR(il, why.c_str());
                break;
            }
            case LMALLOC:     // cudaMalloc(&p, words): p = new device memory (zeroed), aligned to 256 bytes
            {
                int pp = S[T - 1], n = S[T], a;
                if (il->GPURUN)
                {
                    CUDAERROR(il, "cudaMalloc is called by the host, not in a kernel");
                    break;
                }
                CURPR->T = T - 1;
                if (n <= 0 || n >= STMAX || pp <= 0 || pp > STMAX)
                {
                    S[T - 1] = 2;   // cudaErrorMemoryAllocation
                    break;
                }
                int start = FINDFRAME(il, n + 63);
                if (start <= 0)
                {
                    il->PS = InterpLocal::PS::RUN;   // report it as CUDA does, by the result
                    S[T - 1] = 2;
                    break;
                }
                a = (start + 63) / 64 * 64;          // 64 words = 256 bytes, as cudaMalloc aligns
                G.ALLOCS[a] = start;
                for (int k = a; k < a + n; k++)
                {
                    S[k] = 0;
                    RS[k] = 0.0;
                    il->SLOCATION[k] = CURPR->PROCESSOR;
                }
                S[pp] = a;
                S[T - 1] = 0;       // cudaSuccess
                break;
            }
            case LMEMCPY:     // cudaMemcpy(dst, src, words, kind)
            {
                int dst = S[T - 3], src = S[T - 2], n = S[T - 1], kind = S[T];
                CURPR->T = T - 3;
                S[T - 3] = 0;
                if (il->GPURUN)
                {
                    CUDAERROR(il, "cudaMemcpy is called by the host, not in a kernel");
                    break;
                }
                if (n <= 0)
                    break;
                if (dst <= 0 || src <= 0 || dst + n > STMAX || src + n > STMAX)
                {
                    il->PS = InterpLocal::PS::REFCHK;
                    break;
                }
                for (int k = 0; k < n; k++)
                {
                    S[dst + k] = S[src + k];
                    RS[dst + k] = RS[src + k];
                }
                double bytes = 4.0 * n, ms;
                if (kind == 1 || kind == 2)       // host to device, device to host: PCIe
                {
                    ms = GM.PCIEUS / 1000.0 + bytes / (GM.PCIEGBS * 1e6);
                    G.COPYMS += ms;
                    G.COPYBYTES += bytes;
                }
                else if (kind == 3)               // device to device: read and write DRAM
                    ms = GM.LAUNCHUS / 1000.0 + 2.0 * bytes / (GM.DRAMGBS * 1e6);
                else
                    ms = 0;                       // host to host: not GPU time
                G.CLOCKMS += ms;
                break;
            }
            case LMEMSET:     // cudaMemset(p, value, words): every word = value
            {
                int p = S[T - 2], v = S[T - 1], n = S[T];
                CURPR->T = T - 2;
                S[T - 2] = 0;
                if (n <= 0)
                    break;
                if (p <= 0 || p + n > STMAX)
                {
                    il->PS = InterpLocal::PS::REFCHK;
                    break;
                }
                for (int k = p; k < p + n; k++)
                {
                    S[k] = v;
                    RS[k] = 0.0;
                }
                G.CLOCKMS += GM.MEMSETUS / 1000.0 + 4.0 * n / (GM.DRAMGBS * 1e6);
                break;
            }
            case LFREE:       // cudaFree(p): p came from cudaMalloc
            {
                auto it = G.ALLOCS.find(S[T]);
                if (S[T] != 0 && (it == G.ALLOCS.end() || !FREEBLOCK(il, it->second)))
                    il->PS = InterpLocal::PS::REFCHK;
                if (it != G.ALLOCS.end())
                    G.ALLOCS.erase(it);
                S[T] = 0;
                break;
            }
            case LSYNC:       // cudaDeviceSynchronize(): kernels are already finished in C*
                CURPR->T = T + 1;
                S[T + 1] = 0;
                break;
            case LCLOCK:      // gpu_clock(): the simulated GPU timeline in milliseconds
                CURPR->T = T + 1;
                pushf(T + 1, G.CLOCKMS);
                break;
            case LSMCOUNT:    // gpu_sm_count(): number of SMs of the model
                CURPR->T = T + 1;
                S[T + 1] = GM.SMS;
                break;
            case LTRACE:      // gpu_trace(on): print a report line for every launch
                G.TRACE = S[T] != 0;
                CURPR->T = T - 1;
                break;
            case LSAMPLE:     // gpu_sample(n): simulate only the first n blocks of a launch
                G.SAMPLE = std::max(0, S[T]);
                CURPR->T = T - 1;
                break;
            case LFMAXF:
                CURPR->T = T - 1;
                pushf(T - 1, std::max(fval(T - 1), fval(T)));
                break;
            case LFMINF:
                CURPR->T = T - 1;
                pushf(T - 1, std::min(fval(T - 1), fval(T)));
                break;
            default:
                fprintf(STDOUT, "execlib (%d) currently unimplemented\n", ID);
                break;
        }
    }
}
