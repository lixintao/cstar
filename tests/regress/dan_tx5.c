/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx5.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: " ispunct # ispunct */
#include <ctype.h>
int main()
{
  int ix;
  char ch;
  for (ix = 33; ix < 36; ++ix)
  {
    ch = (char)ix;
    if (ispunct(ch))
      cout << ch << " ispunct" << endl;
  }
  return 0;
}
