/* Programs written for Dan Evans' Chapter 13: the copy directions cudaHostToDevice ...,
   and ARCHITECTURE GPU(blocks, grid columns, threads, block columns), which does not shape
   a launch with ints (1-D, as in CUDA).  When a kernel reads threadIdx.y or blockIdx.y
   (then 0) after such a launch, the simulator says once how to launch with dim3.
   vadd uses the general index formula of Ch. 13.5, which is also right for 1-D blocks.
   EXPECT: CUDA NOTE: vadd<<<2, 32>>> ran 1-D blocks
   EXPECT: dim3(8, 8)
   EXPECT: errors 0 */
#define GridBlocks 2
#define GridColumns 1
#define BlockThreads 64
#define BlockColumns 8
ARCHITECTURE GPU(GridBlocks, GridColumns, BlockThreads, BlockColumns);
#include <stdlib.h>
#include <cuda_runtime.h>
#define LEN 64
__global__ void vadd(float *a, float *b, float *c, int n)
{
    int i;
    i = (blockIdx.y * gridDim.x + blockIdx.x) * (blockDim.x * blockDim.y) +
        threadIdx.y * blockDim.x + threadIdx.x;
    if (i < n) c[i] = a[i] + b[i];
}
float a[LEN], b[LEN], c[LEN];
main()
{
    float *da, *db, *dc;
    int i, errors;
    for (i = 0; i < LEN; i++) { a[i] = i; b[i] = 1; }
    cudaMalloc(&da, LEN); cudaMalloc(&db, LEN); cudaMalloc(&dc, LEN);
    cudaMemcpy(da, a, LEN, cudaHostToDevice);
    cudaMemcpy(db, b, LEN, cudaHostToDevice);
    vadd<<<2, 32>>>(da, db, dc, LEN);
    vadd<<<2, 32>>>(da, db, dc, LEN);
    cudaMemcpy(dc, dc, LEN, cudaDeviceToDevice);
    cudaMemcpy(c, dc, LEN, cudaDeviceToHost);
    errors = 0;
    for (i = 0; i < LEN; i++) if (c[i] != i + 1) errors++;
    cout << "errors " << errors << endl;
}
