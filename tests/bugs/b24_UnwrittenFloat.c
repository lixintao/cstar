/* A float that was never written, or was cleared by cudaMemset, reads as 0.0.
   It read as the last float that the stack word had held.
   EXPECT: malloc 0.000000
   EXPECT: chained 0.000000
   EXPECT: function 0.000000
   EXPECT: memset 0.000000
   EXPECT: sum 7.500000
   EXPECT: struct 0.000000
   EXPECT: stream 0.000000 */
#include <stdlib.h>
#include <cuda.h>
struct pair { float a; float b; };
float get(float *p) { return *p; }
int main() {
  float *g; float *d; float x; float y;
  struct pair u; struct pair *q;
  float stream s;
  g = (float *)malloc(16);
  x = 5.25;
  cout << "start " << x << endl;
  cout << "malloc " << *(g + 2) << endl;
  x = 6.25;
  cout << "x " << x << " chained " << (y = *(g + 1)) << endl;
  cout << "x " << x << " function " << get(g + 3) << endl;
  *(g + 2) = 4.5;
  cudaMemset(g, 0, 16);
  cout << "x " << x << " memset " << *(g + 2) << endl;
  x = 7.5;
  cout << "sum " << x + *(g + 2) << endl;
  q = (struct pair *)malloc(8);   /* may reuse a freed block, with its old contents, as in C */
  cudaMemset(q, 0, 8);
  u = *q;
  cout << "x " << x << " struct " << u.b << endl;
  send(s, *(g + 2));
  x = 8.5;
  recv(s, y);
  cout << "x " << x << " stream " << y << endl;
  return 0;
}
