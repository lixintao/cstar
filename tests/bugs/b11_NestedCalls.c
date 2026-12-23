/* Issue 33: a function call as the argument of another call, and calls inside
   expressions, including library functions.
   EXPECT: nested 13 9 4.0 */
#include <math.h>
int sq(int x) { return x * x; }
int add(int a, int b) { return a + b; }
int r1, r2;
float r3;
main() {
  r1 = add(sq(2), sq(3));
  r2 = sq(add(1, 2)) + sq(sq(add(1, 2)) - 6) - 9;
  r3 = sqrt(sq(add(1, 1)) * 4);
  cout << "nested " << r1 << " " << r2 << " " << r3 << endl;
}
