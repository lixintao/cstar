/* rand() gives the same sequence on Windows, macOS and Linux (the Microsoft C library
   generator, seed 1), and RAND_MAX matches its range, so rand() / RAND_MAX is in [0, 1].
   EXPECT: rand 41 18467 6334 max 32767 fraction ok */
#include <stdlib.h>
int a, b, c, i, ok;
float x;
main() {
  a = rand(); b = rand(); c = rand();
  ok = 1;
  for (i = 0; i < 1000; i++) {
    x = (float) rand() / RAND_MAX;
    if (x < 0 || x > 1) ok = 0;
  }
  cout << "rand " << a << " " << b << " " << c << " max " << RAND_MAX;
  if (ok) cout << " fraction ok" << endl;
  else cout << " fraction WRONG" << endl;
}
