/* A stream between two processes. */
int stream s;
int v;
main() {
  fork
    send(s, 42);
  recv(s, v);
  join;
  cout << v << endl;
}
