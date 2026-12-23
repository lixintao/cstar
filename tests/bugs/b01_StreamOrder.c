/* EXPECT: received 1 2 3 */
/* Minimal reproduction of the "lost message" bug: one sender, one reader, one stream.
   The stream is not moved, so until the reader's first recv its location is processor 0.
   The sender (processor 14) sends 1 before the reader (processor 15) has claimed the stream:
   that message is timed for the 3-link route 14 -> 0 (300 time units with DELAY 100).
   The reader claims the stream, then the sender sends 2 and 3, timed for the 1-link route
   14 -> 15 (100 units), so they arrive before 1. Messages from one sender to one stream
   must stay in FIFO order.
   Expected output: received 1 2 3.  cstar.exe v2.3 (and upstream before the fix): 2 3 1.
   The busy loops place the reader's first recv between the first and second send. */
/* CSTAR-SWEEP: DELAY 100 */
ARCHITECTURE HYPERCUBE(4);
int stream s;
int i;

void Sender() {
  int w;
  send(s, 1);
  for (w = 1; w <= 14; w++) ;
  send(s, 2);
  send(s, 3);
}

void Reader() {
  int a, b, c, w;
  for (w = 1; w <= 2; w++) ;
  recv(s, a); recv(s, b); recv(s, c);
  cout << "received " << a << " " << b << " " << c << "  (expected 1 2 3)" << endl;
}

main() {
  forall i = 0 to 1 @(14 + i) do
    if (i == 0) Sender(); else Reader();
}
