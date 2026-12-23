/* CUDA in C*: a 1-D kernel launch, guard for the partial last block, copies both ways.
   EXPECT: errors 0
   EXPECT: SIMULATED GPU (Tesla T4 model): 1 KERNEL LAUNCH */
#include <stdlib.h>
#include <cuda.h>
#define LEN 1000
__global__ void vadd(float *a, float *b, float *q, int n)
{
    int i;
    i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) q[i] = a[i] + b[i];
}
float a[LEN], b[LEN], q[LEN];
main()
{
    float *da, *db, *dq;
    int i, errors;
    for (i = 0; i < LEN; i++) { a[i] = i; b[i] = 2 * i; }
    cudaMalloc(&da, LEN); cudaMalloc(&db, LEN); cudaMalloc(&dq, LEN);
    cudaMemcpy(da, a, LEN, cudaMemcpyHostToDevice);
    cudaMemcpy(db, b, LEN, cudaMemcpyHostToDevice);
    vadd<<<(LEN + 255) / 256, 256>>>(da, db, dq, LEN);
    cudaMemcpy(q, dq, LEN, cudaMemcpyDeviceToHost);
    errors = 0;
    for (i = 0; i < LEN; i++) if (q[i] != 3 * i) errors++;
    cout << "errors " << errors << endl;
}
