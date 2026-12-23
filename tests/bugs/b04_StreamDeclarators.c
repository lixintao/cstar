/* Issues 31 and 42: every declarator of a stream declaration is a stream.
   "int stream a, b;" "int stream c[3], stream d[3];" "rowtype stream u[2], stream v[2];"
   EXPECT: streams ok 6 */
typedef float rowtype[4];
int stream a, b;
int stream c[3], stream d[3];
rowtype stream u[2], stream v[2];
rowtype r, s;
int x, y, ok;
main() {
  ok = 0;
  send(a, 1); send(b, 2); recv(a, x); recv(b, y); if (x == 1 && y == 2) ok++;
  send(c[1], 3); send(d[2], 4); recv(c[1], x); recv(d[2], y); if (x == 3) ok++; if (y == 4) ok++;
  r[1] = 5; send(u[1], r); send(v[1], r); recv(u[1], s); if (s[1] == 5) ok++;
  recv(v[1], s); if (s[1] == 5) ok++;
  if (!a?? && !v[1]??) ok++;
  cout << "streams ok " << ok << endl;
}
