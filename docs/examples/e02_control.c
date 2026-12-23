/* Control flow: if/else, while, for, break, short-circuit &&. */
int i, n;
main() {
  n = 0;
  if (n == 0 && i < 5)
    n = 1;
  else
    n = 2;
  while (n < 10)
    n = n * 2;
  for (i = 1; i <= 3; i++) {
    if (i == 2) break;
    n += i;
  }
  cout << n << endl;
}
