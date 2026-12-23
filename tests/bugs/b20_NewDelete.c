/* "new T" allocates a T and gives its address; "delete p" releases it.  The compiler
   emitted opcodes 99 and 100 for them, but the simulator never executed those opcodes,
   so new gave a garbage pointer.
   EXPECT: new 5 2.500000 deleted */
int *p;
float *q;
main() {
  p = new int;
  q = new float;
  *p = 5;
  *q = 2.5;
  cout << "new " << *p << " " << *q;
  delete p;
  delete q;
  if (p == NULL) cout << " deleted" << endl;
  else cout << " NOT deleted" << endl;
}
