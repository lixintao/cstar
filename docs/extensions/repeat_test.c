/* repeat: the count is evaluated once; nesting, break and continue work. */
int i, n;
int fact5() {
  int f, k;
  f = 1; k = 1;
  repeat (5) {
    f = f * k;
    k++;
    if (k > 100) return 0;
  }
  return f;
}
main() {
  n = 0;
  repeat (3)
    repeat (4)
      n++;
  cout << "nested " << n << endl;
  i = 0;
  repeat (10) {
    i++;
    if (i == 7) break;
    if (i % 2 == 0) continue;
    n = n + 100;
  }
  cout << "i " << i << " n " << n << endl;
  repeat (0) cout << "never" << endl;
  cout << "fact " << fact5() << endl;
}
