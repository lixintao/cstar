/* Large float literals and full-precision literals.
   EXPECT: big 2147483647.0
   EXPECT: pi 3.14159265358979 */
float big, pi, m;
main() {
  big = 2147483647.0;
  m = 1000000.0 * 65536.0;
  pi = 3.14159265358979;
  cout.precision(11); cout << "big " << big << endl;
  cout.precision(15); cout << "pi " << pi << endl;
  cout << "m " << m << " " << 1.5e10 << endl;
}
