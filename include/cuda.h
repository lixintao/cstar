/* cuda.h -- CUDA in C* (CS610): kernels run on a simulated NVIDIA Tesla T4.

   Write kernels as in CUDA C:
       __global__ void scale(float *x, float a, int n) {
           int i = blockIdx.x * blockDim.x + threadIdx.x;
           if (i < n) x[i] = a * x[i];
       }
   and launch them with  scale<<<blocks, threads>>>(dx, 2.0, n);
   The grid and block sizes may be ints, dim3 variables, or dim3(x, y) / dim3(x, y, z).
   threadIdx, blockIdx, blockDim, gridDim (.x .y .z), __shared__, __syncthreads(),
   atomics and warp shuffles work as in CUDA.  __device__, __host__, __forceinline__,
   __restrict__ and __constant__ are accepted and ignored.

   Differences from CUDA:
   - sizeof of every type is 1 (one C* word), so sizes are in words: cudaMalloc(&p, n)
     allocates n floats or ints, and cudaMemcpy(dst, src, n, kind) copies n words.  For
     timing, one word counts as 4 bytes, as a float or int on the GPU.
   - A launch runs the kernel to completion before the program continues.
   - Device memory and host memory are both the C* memory; cudaMemcpy still copies, and
     charges the time of the PCIe transfer.
   - Time: gpu_clock() gives the simulated GPU time in milliseconds (kernels, copies,
     memsets), the equivalent of timing with CUDA events.  gpu_trace(1) prints, after
     every launch, its modelled time and what limits it.
   - cout works in a kernel (CUDA uses printf): each thread's text is written one whole
     line at a time, and each thread has its own cout.width and precision.
   - No function-like macros in C*: call CUDA functions directly (no CUDA_CHECK).
   - Programs written for Dan Evans' Chapter 13: cudaHostToDevice ... (below) are accepted,
     and so is ARCHITECTURE GPU(...), but it does not shape launches: an int launch
     k<<<b, t>>> is 1-D as in CUDA.  Use dim3 for 2-D blocks; the simulator prints a
     CUDA NOTE when a kernel reads threadIdx.y or blockIdx.y after an int launch.
   - C* rules still apply: names are not case-sensitive (tile and TILE clash), there are
     no templates (pass a flag instead), no 1-byte types (an unsigned char image is an
     int array), and variables are declared at the top of a function.
   - Streams, cudaMemcpyAsync and events are not modelled: everything runs in order.
   - Large launches take long to simulate.  gpu_sample(n) simulates only the first n
     blocks (rounded up to whole waves of blocks on the 40 SMs) and scales the time; the
     results in memory are then incomplete, so use it for timing only.

   The timing model (src/interpreter/cuda.cpp) counts, for every warp instruction, the
   issue slots, the 32-byte memory sectors (coalescing), L1/L2 cache hits, shared-memory
   bank conflicts, atomics on the same address and the latency each warp waits for; the
   kernel time is that of the most limiting resource: SM instruction issue, DRAM or L2
   bandwidth, atomics, or memory latency.  Its constants were calibrated on the course's
   T4 measurements (labs 1-6), so times are close to a real T4, and the ranking of the
   versions of a kernel, and the reasons, are those of the real GPU. */

#define cudaMemcpyHostToHost 0
#define cudaMemcpyHostToDevice 1
#define cudaMemcpyDeviceToHost 2
#define cudaMemcpyDeviceToDevice 3
/* the shorter names used in Dan Evans' C* CUDA chapter (Chapter 13) */
#define cudaHostToDevice cudaMemcpyHostToDevice
#define cudaDeviceToHost cudaMemcpyDeviceToHost
#define cudaDeviceToDevice cudaMemcpyDeviceToDevice
#define cudaSuccess 0
#define warpSize 32
#define FULL_MASK -1

typedef struct {int x, y, z;} dim3;

/* atomic operations: the old value is returned; the target may be an int or a float */
float atomicAdd(void *address, float val);
float atomicSub(void *address, float val);
float atomicMax(void *address, float val);
float atomicMin(void *address, float val);
float atomicExch(void *address, float val);
float atomicCAS(void *address, float compare, float val);

/* synchronization and warp shuffles (in kernels only) */
void __syncthreads(void);
float __shfl_down_sync(int mask, float var, int delta);
float __shfl_up_sync(int mask, float var, int delta);
float __shfl_xor_sync(int mask, float var, int laneMask);
float __shfl_sync(int mask, float var, int srcLane);

/* the runtime (on the host); the result is cudaSuccess */
int cudaMalloc(void *devPtrAddress, int words);
int cudaMemcpy(void *dst, void *src, int words, int kind);
int cudaMemset(void *devPtr, int byteValue, int words);
int cudaFree(void *devPtr);
int cudaDeviceSynchronize(void);

/* the simulated GPU */
float gpu_clock(void);        /* GPU time so far in ms */
int gpu_sm_count(void);       /* 40 streaming multiprocessors (Tesla T4) */
void gpu_trace(int on);       /* 1: report every kernel launch */
void gpu_sample(int blocks);  /* > 0: simulate only the first blocks of each launch (timing only) */

/* float math */
float fmaxf(float a, float b);
float fminf(float a, float b);
float sqrtf(float x);
float fabsf(float x);
float expf(float x);
float logf(float x);
float sinf(float x);
float cosf(float x);
