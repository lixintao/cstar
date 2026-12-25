/* VARIATION ON: the random number seed typed at the first RUN sets the processor speeds of
   that same run. The speeds used to be drawn before the seed was read, so in the first run
   every processor had speed 0.001 and all times were about 0.
   EXPECT: SEQUENTIAL EXECUTION TIME: 12907
   EXPECT: PARALLEL EXECUTION TIME: 3545 */
/* CSTAR: VARIATION ON */
ARCHITECTURE HYPERCUBE(3);
int i;
void Work(int k) {
  int j, s;
  s = 0;
  for (j = 0; j < 200; j++) s = s + k;
}
main() {
  forall i = 0 to 7 do Work(i);
  cout << "done" << endl;
}
