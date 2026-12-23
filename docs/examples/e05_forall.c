/* forall with grouping: process creation. */
int i;
int a[13];
main() {
  forall i = 1 to 12 grouping 4 do
    a[i] = i * i;
  cout << a[12] << endl;
}
