/* fork and join. */
int x, y;
main() {
  fork
    x = 10;
  y = 20;
  join;
  cout << x + y << endl;
}
