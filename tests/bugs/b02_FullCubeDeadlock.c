/* EXPECT: sum of TRUE results = 48 */
/* Reproduction: false "DEADLOCK: All Processes are Blocked" while a process is runnable.
   16 processes on HYPERCUBE(4), one per processor (processor 0 also holds main), run the
   Multiple Aggregation of Figure 8.11 four times, after an uneven amount of busy work.
   Observed with cstar.exe v2.3c++ (parallel-20260505): the simulator reports DEADLOCK
   although STATUS shows process 16 (on processor 15) in state RUNNING, "can dispatch",
   with an empty stack (S[T] = 0). Each process should report 3 TRUE results (48 total).
   The same program runs correctly (a) without the busy loop, or (b) on HYPERCUBE(5),
   i.e. when some processors are left free. Workaround: run
   the processes on a subcube of a larger hypercube. */
ARCHITECTURE HYPERCUBE(4);
#define maxp 16
#define maxd 5
boolean stream aggchan[maxp][maxd+1];
int stream out;
int i, k, v, total;

boolean Aggregate(boolean mydone, int d) {
  int mynum, partner, bitvalue, stage;
  boolean hisdone;
  mynum = Self;
  bitvalue = 1;
  for (stage = 1; stage <= d; stage++) {
    if (mynum / bitvalue % 2 == 0) partner = mynum + bitvalue;
    else partner = mynum - bitvalue;
    send(aggchan[partner][stage], mydone);
    recv(aggchan[mynum][stage], hisdone);
    mydone = mydone && hisdone;
    bitvalue = 2 * bitvalue;
  }
  return mydone;
}

void Proc(int me) {
  int r, w, cnt;
  boolean res;
  cnt = 0;
  for (r = 1; r <= 4; r++) {
    for (w = 1; w <= me * 50; w++) ;
    res = Aggregate(r != 2 || me != 9, 4);
    if (res) cnt = cnt + 1;
  }
  send(out, cnt);
}

main() {
  for (i = 0; i < maxp; i++)
    for (k = 1; k <= maxd; k++) move aggchan[i][k] to i;
  move out to 0;
  forall i = 0 to maxp - 1 @i do
    Proc(i);
  total = 0;
  for (i = 0; i < maxp; i++) { recv(out, v); total = total + v; }
  cout << "sum of TRUE results = " << total << " (expected 16 * 3 = 48)" << endl;
}
