/* cout in a kernel: the threads of a warp execute every << together, but each thread's
   text is written one whole line at a time (as CUDA's printf keeps one call together),
   and every thread has its own width (cout.width) and precision.
   EXPECT: thread 0 of block 0 square 0 root 0.00
   EXPECT: thread 3 of block 1 square 9 root 1.7
   EXPECT: thread 2 of block 0 square 4 root 1.4 thread 3 of block 0 square 9 root 1.7
   EXPECT: host again 7 */
#include <stdlib.h>
#include <cuda.h>
__global__ void show(int dummy)
{
    int t;
    t = threadIdx.x;
    cout.precision(2);
    cout << "thread " << t << " of block " << blockIdx.x << " square ";
    cout.width(1);
    cout << t * t << " root " << sqrtf(t) << endl;
}
main()
{
    show<<<2, 4>>>(0);
    cout.width(1);
    cout << "host again " << 7 << endl;
}
