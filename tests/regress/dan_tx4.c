/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx4.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: 4! == 24 */
int nfact(int n)
{
  if (n <= 2)
    return 2;
  return n * nfact(n - 1);
}
int main()
{
  int ix, n;
  n = 4;
  /*
  ix = nfact(n);
  */
  cout << n << "! ==" << nfact(n) << endl;
}
