/* CUDA in C*: global and shared atomics on ints and floats (a histogram), atomicCAS,
   atomicExch, atomicSub.
   EXPECT: histogram ok
   EXPECT: float total 2048
   EXPECT: cas 1 exch 7 sub -100 */
#include <cuda.h>
#define BINS 16
__global__ void hist(int *img, int *h, int n)
{
    __shared__ int loc[BINS];
    int i;
    if (threadIdx.x < BINS) loc[threadIdx.x] = 0;
    __syncthreads();
    i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) atomicAdd(&loc[img[i]], 1);
    __syncthreads();
    if (threadIdx.x < BINS) atomicAdd(&h[threadIdx.x], loc[threadIdx.x]);
}
__global__ void fsum(float *t)
{
    atomicAdd(t, 0.5);
}
__global__ void misc(int *v)
{
    if (threadIdx.x == 0) atomicCAS(&v[0], 0, 1);
    if (threadIdx.x == 1) atomicExch(&v[1], 7);
    atomicSub(&v[2], 1);
}
int img[1000], h[BINS], ref[BINS], v[3];
main()
{
    int *dimg, *dh, *dv;
    float *dt;
    float t;
    int i, ok;
    for (i = 0; i < 1000; i++) img[i] = (i * 7) % BINS;
    cudaMalloc(&dimg, 1000); cudaMalloc(&dh, BINS); cudaMalloc(&dt, 1); cudaMalloc(&dv, 3);
    cudaMemcpy(dimg, img, 1000, cudaMemcpyHostToDevice);
    cudaMemset(dh, 0, BINS);
    hist<<<4, 256>>>(dimg, dh, 1000);
    cudaMemcpy(h, dh, BINS, cudaMemcpyDeviceToHost);
    ok = 1;
    for (i = 0; i < BINS; i++) ref[i] = 0;
    for (i = 0; i < 1000; i++) ref[img[i]]++;
    for (i = 0; i < BINS; i++) if (h[i] != ref[i]) ok = 0;
    if (ok) cout << "histogram ok" << endl;
    else cout << "histogram WRONG" << endl;
    cudaMemset(dt, 0, 1);
    fsum<<<16, 256>>>(dt);
    cudaMemcpy(&t, dt, 1, cudaMemcpyDeviceToHost);
    cout << "float total " << t << endl;
    cudaMemset(dv, 0, 3);
    misc<<<1, 100>>>(dv);
    cudaMemcpy(v, dv, 3, cudaMemcpyDeviceToHost);
    cout << "cas " << v[0] << " exch " << v[1] << " sub " << v[2] << endl;
}
