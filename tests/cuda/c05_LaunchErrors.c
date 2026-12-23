/* CUDA in C*: a run-time launch error is reported, not a crash.
   EXPECT: too many threads per block
   EXPECT-HALT */
#include <cuda.h>
__global__ void k(int *p) { p[threadIdx.x] = 1; }
main()
{
    int *d;
    cudaMalloc(&d, 2048);
    k<<<1, 2048>>>(d);
}
