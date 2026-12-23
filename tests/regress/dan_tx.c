/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: value -1 -1 value -1 value -1 */
#include <stdlib.h>
char nms[16];
int aa(char nm, char *nlst)
{
  return -1;
}
int bb(int sb)
{
  cout << "value" << sb << endl;
  return 4;
}
int cc(int sb, int sb2)
{
  cout << "value" << sb2 << endl;
  return 5;
}
int main()
{
  int ix;
  float ff;
  ix = aa('A', &nms[0]);
  bb(ix);
  cout << ix << endl;
  /*
  */
  ff = rand();
  bb(aa('A', &nms[0]));
  cc(0, aa('A', &nms[0]));
}
