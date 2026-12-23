/* EXPECT:   1
   EXPECT:  11
   EXPECT: 5    7    8    9    4   11    1    2
   EXPECT: 40 */
/* Local declarations with the type modifiers unsigned, long and short.
   Before the fix, a local "unsigned int x;" or "long x;" made the compiler loop forever
   with no message (globals and parameters were fine). */
#include <stdlib.h>
#include <cuda.h>

unsigned g;
long h;

__global__ void fill(int *o) {
    unsigned int i = blockIdx.x * blockDim.x + threadIdx.x;
    o[i] = i;
}

int main() {
    unsigned int a = 5;
    unsigned b;
    long c;
    long long d = 9;
    short int e = 4;
    unsigned long f = 11;
    int i;
    int *dev;
    int host[64];
    b = 7;
    c = 8;
    g = 1;
    h = 2;
    for (i = 0; i < 2; i++) {
        unsigned int t = i * 10;
        const int k = 1;
        cout << t + k << endl;
    }
    cout << a << " " << b << " " << c << " " << d << " " << e << " " << f << " " << g << " " << h << endl;
    cudaMalloc(&dev, 64);
    fill<<<2, 32>>>(dev);
    cudaMemcpy(host, dev, 64, cudaMemcpyDeviceToHost);
    cout << host[40] << endl;
    return 0;
}
