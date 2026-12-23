/* A CUDA kernel: launch and thread index. */
#include <cuda.h>
__global__ void square(int *v) {
  int i;
  i = blockIdx.x * blockDim.x + threadIdx.x;
  v[i] = i * i;
}
int *d;
int h[64];
main() {
  cudaMalloc(&d, 64 * sizeof(int));
  square<<<2, 32>>>(d);
  cudaMemcpy(h, d, 64 * sizeof(int), cudaMemcpyDeviceToHost);
  cout << h[63] << endl;
}
