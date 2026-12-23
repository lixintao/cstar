/* Arrays, structs and pointers: address arithmetic. */
struct point { int px; float py; };
int m[4][5];
struct point p, *q;
main() {
  m[2][3] = 7;
  p.py = 1.5;
  q = &p;
  q->px = m[2][3];
  cout << p.px << endl;
}
