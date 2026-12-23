/* Issue 37: at the end of a run the simulator reports streams that still hold
   unread messages.
   EXPECT: 2 UNREAD MESSAGES IN STREAM */
int stream s;
main() { send(s, 1); send(s, 2); cout << "sent" << endl; }
