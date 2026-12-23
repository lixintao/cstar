/* #include "file" of C* source (a library of functions), from Dan Evans' release 2.3,
   with #define before ARCHITECTURE and memcpy from stdlib.h.
   EXPECT: copy 0 10 20 30 40
   EXPECT: twice 42 average 20.0 */
#define NP 4
ARCHITECTURE SHARED(NP);
#include <stdlib.h>
#include "inc_library.inc"
float a[5], b[5];
int main()
{
  int i;
  for (i = 0; i < 5; i++) a[i] = i * 10;
  memcpy(b, a, 5);
  cout << "copy";
  for (i = 0; i < 5; i++) cout << " " << (int) b[i];
  cout << endl;
  cout.precision(1);
  cout << "twice " << twice(21) << " average " << average(b, 5) << endl;
}
