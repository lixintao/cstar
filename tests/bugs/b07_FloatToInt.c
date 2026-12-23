/* C converts a float to int on assignment, argument passing and return (truncation
   toward zero), as in Section 2.7 "idx = thisvalue".
   EXPECT: conversions 3 -3 7 2 */
int i, j, k, m;
float x;
int half(int v) { return v / 2; }
int trunc2(float f) { return f; }
main() {
  x = 3.9; i = x;
  x = -3.9; j = x;
  k = trunc2(7.5);
  m = half(5.7);
  cout << "conversions " << i << " " << j << " " << k << " " << m << endl;
}
