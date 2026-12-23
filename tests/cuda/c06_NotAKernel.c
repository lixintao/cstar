/* CUDA in C*: only a __global__ function can be launched with <<<...>>>.
   EXPECT-COMPILE-ERROR */
#include <cuda.h>
void f(int *p) { p[0] = 1; }
main()
{
    int *d;
    cudaMalloc(&d, 1);
    f<<<1, 1>>>(d);
}
