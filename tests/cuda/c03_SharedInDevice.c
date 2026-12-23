/* CUDA in C*: __shared__ memory, __syncthreads, warp shuffles, and a __shared__ array
   declared inside a __device__ function.  (Bug fixed: a call cleared DISPLAY[SHLEV], so a
   __device__ function addressed its shared array from -1: a pointer error, or, worse,
   silently some other memory.)
   EXPECT: block sums ok
   EXPECT: max 255 */
#include <math.h>
#include <cuda.h>
__device__ float block_sum(float v)
{
    __shared__ float part[32];
    int lane, warp, o;
    lane = threadIdx.x % 32;
    warp = threadIdx.x / 32;
    for (o = 16; o > 0; o /= 2) v += __shfl_down_sync(FULL_MASK, v, o);
    if (lane == 0) part[warp] = v;
    __syncthreads();
    v = (threadIdx.x < blockDim.x / 32) ? part[lane] : 0.0;
    if (warp == 0)
        for (o = 16; o > 0; o /= 2) v += __shfl_down_sync(FULL_MASK, v, o);
    return v;
}
__global__ void sums(float *x, float *s)
{
    float v;
    v = block_sum(x[blockIdx.x * blockDim.x + threadIdx.x]);
    if (threadIdx.x == 0) s[blockIdx.x] = v;
}
__global__ void maxall(float *x, float *m)
{
    __shared__ float t[256];
    int k;
    t[threadIdx.x] = x[threadIdx.x];
    __syncthreads();
    for (k = 128; k > 0; k /= 2) {
        if (threadIdx.x < k) t[threadIdx.x] = fmaxf(t[threadIdx.x], t[threadIdx.x + k]);
        __syncthreads();
    }
    if (threadIdx.x == 0) atomicMax(m, t[0]);
}
float x[1024], s[4];
main()
{
    float *dx, *ds, *dm;
    float m;
    int i, ok;
    for (i = 0; i < 1024; i++) x[i] = i % 256;
    cudaMalloc(&dx, 1024); cudaMalloc(&ds, 4); cudaMalloc(&dm, 1);
    cudaMemcpy(dx, x, 1024, cudaMemcpyHostToDevice);
    sums<<<4, 256>>>(dx, ds);
    cudaMemcpy(s, ds, 4, cudaMemcpyDeviceToHost);
    ok = 1;
    for (i = 0; i < 4; i++) if (s[i] != 255 * 128) ok = 0;
    if (ok) cout << "block sums ok" << endl;
    else cout << "block sums WRONG " << s[0] << endl;
    cudaMemset(dm, 0, 1);
    maxall<<<1, 256>>>(dx, dm);
    cudaMemcpy(&m, dm, 1, cudaMemcpyDeviceToHost);
    cout << "max " << m << endl;
}
