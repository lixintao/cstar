/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx2.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: value -1 4 == 4 */
char nms[16];
int aa(char nm, char *nlst)
{
  return -1;
}
int bb(int sb)
{
  cout << "value" << sb << endl;
  return 4;
}
int main()
{
  int t1;
  t1 = bb(aa('A', &nms[0]));
  cout << "4 ==" << t1 << endl;
}
