/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx6.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: aa 0 bb 1 cc 2 dd 3 aa 4 */
#define CAS 4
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
  int ix, lim;
  lim = 5;
  for (ix = 0; ix < lim; ++ix)
  {
    fork [ix] 
    {
      switch (ix % CAS)
      {
      case 0:
        aa(ix);
        break;
      case 1:
        bb(ix);
        break;
      case 2:
        cc(ix);
        break;
      case 3:
        dd(ix);
        break;
      default:
        cout << "logic error" << endl;
        break;
      }
    }
  }
  for (ix = 0; ix < lim; ++ix)
  {
    join;
  }
}
