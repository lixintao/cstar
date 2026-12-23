/* && and || evaluate their right operand only when needed (C semantics), so a guard
   such as "j < n && a[j] > x" never indexes past the array.
   EXPECT: found at 10 calls 0 */
#define n 10
int a[n], j, calls;
boolean side() { calls++; return true; }
main() {
  for (j = 0; j < n; j++) a[j] = j;
  j = 0;
  while (j < n && a[j] < 100) j++;
  calls = 0;
  if (j == n || side()) cout << "found at " << j;
  if (j != n && side()) cout << " wrong";
  cout << " calls " << calls << endl;
}
