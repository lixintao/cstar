/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx8.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: integer stream size 2 sending 1 received 1 sending 2 received 2 sending 3 received 3 sending 4 received 4 */
#include <stdlib.h>
struct DS {
int stream ist;
int *a;
} d1;

int main() {
  int imsg = 2, omsg = 0;
  int stream *isp;
  struct DS *d1p;
  isp = &d1.ist;
  d1p = calloc(1, 16);
  d1p->a = &imsg;
  cout << "integer stream size " << sizeof(struct DS) << endl;
  for (imsg = 1; imsg <= 4; ++imsg)
  {
    cout << "sending " << imsg << endl;
    SEND(d1p->ist, imsg);
    RECV(d1p->ist, omsg);
    cout << "received " << omsg << endl;
  }
  free(d1p);
  return 0;
}
