/* A pointer can be indexed like an array: p[i] means *(p + i).
   EXPECT: pointer index 10 20 30 60.000000 */
#include <stdlib.h>
int a[3], *p, s;
float *q;
main() {
  p = &a[0];
  p[0] = 10; p[1] = 20; *(p + 2) = 30;
  q = (float *) malloc(3);
  q[2] = 60;
  cout << "pointer index " << a[0] << " " << a[1] << " " << p[2] << " " << q[2] << endl;
}
