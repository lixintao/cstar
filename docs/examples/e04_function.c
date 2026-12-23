/* A recursive function: frames, arguments, results. */
int fact(int n) {
  if (n <= 1)
    return 1;
  return n * fact(n - 1);
}
main() {
  cout << fact(5) << endl;
}
