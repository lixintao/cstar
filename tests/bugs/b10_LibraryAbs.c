/* abs() is declared in math.h (Appendix B.5) and in stdlib.h.
   EXPECT: abs 2 7 */
#include <math.h>
int r, s;
main() { r = abs(3 - 5); s = abs(7); cout << "abs " << r << " " << s << endl; }
