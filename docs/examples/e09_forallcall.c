/* forall of a function call: the child evaluates the arguments on the parent's processor. */
int i;
int a[5];
void work(int k) {
  a[k] = self;
}
main() {
  forall i = 1 to 4 do
    work(i);
  cout << a[4] << endl;
}
