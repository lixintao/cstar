/* switch: the case table. */
int k, r;
main() {
  k = 2;
  switch (k) {
    case 1: r = 10; break;
    case 2: r = 20; break;
    default: r = 0;
  }
  cout << r << endl;
}
