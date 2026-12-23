/* An output line longer than 150 characters must not halt the program (issue 38).
   EXPECT: line done */
int i;
main() {
  for (i = 1; i <= 60; i++) cout << i;
  cout << endl << "line done" << endl;
}
