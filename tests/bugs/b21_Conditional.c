/* The conditional operator c ? a : b (added for the CUDA labs): nested, mixed int/float.
   EXPECT: cond             2.500000             1.000000   -1   0   1   20  -3    7 */
int n, i, a[5];
float x, y;
int sgn(int v) { return (v > 0) ? 1 : (v < 0) ? -1 : 0; }
main() {
  n = 7;
  x = (n > 5) ? 2.5 : 1;
  y = (n < 5) ? 2.5 : 1;
  for (i = 0; i < 5; i++) a[i] = (i % 2 == 0) ? i * 10 : -i;
  cout << "cond " << x << " " << y << " " << sgn(-4) << sgn(0) << sgn(9) << " " << a[2] << a[3] << " " << ((n > 3 && n < 9) ? n : 0) << endl;
}
