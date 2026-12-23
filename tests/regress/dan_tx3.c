/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx3.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: aa 1 aa 2 bb 2 bb 3 cc 3 cc 4 dd 4 dd 5 value from 1 : 5 value from 2 : 6 */
int aa(int ix)
{
  cout << "aa" << ix << endl;
  return ix + 1;
}
int bb(int ix)
{
  cout << "bb" << ix << endl;
  return ix + 1;
}
int cc(int ix)
{
  cout << "cc" << ix << endl;
  return ix + 1;
}
int dd(int ix)
{
  cout << "dd" << ix << endl;
  return ix + 1;
}
int main()
{
  int ix, rt, lim;
  lim = 2;
  forall ix = 1 to lim do
  {
    rt = dd(cc(bb(aa(ix))));
    cout << "value from" << ix << " :" << rt << endl;
  }
}
