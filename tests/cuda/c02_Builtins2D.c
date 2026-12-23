/* CUDA in C*: dim3 grid and block, every built-in index (threadIdx, blockIdx, blockDim,
   gridDim .x/.y), dim3(...) in a launch.
   EXPECT: sum 1 ok
   EXPECT: sum 2 ok */
#include <cuda.h>
__global__ void ids(int *out, int w)
{
    int x, y;
    x = blockIdx.x * blockDim.x + threadIdx.x;
    y = blockIdx.y * blockDim.y + threadIdx.y;
    out[y * w + x] = 1000 * y + x + 0 * gridDim.x * gridDim.y;
}
int h[64 * 16];
void check(int k)
{
    int x, y, bad;
    bad = 0;
    for (y = 0; y < 16; y++)
        for (x = 0; x < 64; x++)
            if (h[y * 64 + x] != 1000 * y + x) bad++;
    if (bad == 0) cout << "sum " << k << " ok" << endl;
    else cout << "sum " << k << " WRONG " << bad << endl;
}
main()
{
    int *d;
    dim3 g, b;
    cudaMalloc(&d, 64 * 16);
    g.x = 4; g.y = 2; g.z = 1;
    b.x = 16; b.y = 8; b.z = 1;
    ids<<<g, b>>>(d, 64);
    cudaMemcpy(h, d, 64 * 16, cudaMemcpyDeviceToHost);
    check(1);
    cudaMemset(d, 0, 64 * 16);
    ids<<<dim3(2, 4), dim3(32, 4)>>>(d, 64);
    cudaMemcpy(h, d, 64 * 16, cudaMemcpyDeviceToHost);
    check(2);
}
