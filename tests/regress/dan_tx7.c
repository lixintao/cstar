/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx7.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: Out starting pid 1 msg: main starting main starting nxt: main after Producer fork main after
   EXPECT: nxt: main after join 1 main after join 1 nxt: Consumer ending Consumer ending nxt: Out ending */
/* simple Producer/Consumer */
#include <string.h>
#define endmarker '\0'
#define MSGLN 25
char stream chan;
char[MSGLN] stream sync_out;
spinlock mlock;
void Producer()
{
  char[MSGLN] msg;
  char ival;
  /*
  cout << "Producer starting" << endl;
  lock(mlock);
  */
  strcpy(msg, "Producer starting");
  send(sync_out, msg);
  /*
  unlock(mlock);
  */
  send(chan, endmarker);
  /*
  cout << "Producer endmsg" << endl;
  lock(mlock);
  */
  strcpy(msg, "Producer ending");
  send(sync_out, msg);
  /*
  unlock(mlock);
  */
}
void Consumer( )
{
  char[MSGLN] msg;
  char rval;
  /*
  cout << "Consumer starting" << endl;
  lock(mlock);
  */
  strcpy(msg, "Consumer starting");
  send(sync_out, msg);
  /*
  unlock(mlock);
  */
  recv(chan, rval); /*Read stream*/
  /*
  lock(mlock);
  */
  strcpy(msg, "Consumer ending");
  send(sync_out, msg);
  /*
  unlock(mlock);
  cout << "Consumer ending" << endl;
  */
  msg[0] = '\0';
  send(sync_out, msg);
}
void strout(char *str)
{
  int i;
  char *cp;
  i = 0;
  cp = str;
  while (*cp != endmarker)
  {
    cout << *cp; 
    cp = str + ++i;
  }
}
void Out()
{
  char msg[MSGLN];
  char ch;
  char *cp;
  int i;
  cout << "Out starting pid" << myid << endl;
  recv(sync_out, msg);
  cout << "msg: ";
  strout(&msg[0]);
  cout << endl;
  while (msg[0] != endmarker)
  {
    for (i = 0; msg[i] != endmarker; ++i)
    {
      /*
      cout << msg[i];
      cp = &msg[i];
      cout << *cp;
      */
      cout << msg[i];
    }
    cout << endl;
    recv(sync_out, msg);
    cout << "nxt: ";
    strout(&msg[0]);
    cout << endl;
  }
  cout << "Out ending" << endl;
}
int main( )
{
  char[MSGLN] msg;
  /*
  lock(mlock);
  */
  strcpy(msg, "main starting");
  send(sync_out, msg);
  /*
  unlock(mlock);
  */
  FORK Out();
  FORK Producer();
  /*
  lock(mlock);
  */
  strcpy(msg, "main after Producer fork");
  send(sync_out, msg);
  /*
  unlock(mlock);
  */
  FORK Consumer();
  /*
  lock(mlock);
  */
  strcpy(msg, "main after Consumer fork");
  send(sync_out, msg);
  /*
  unlock(mlock);
  */
  join;
  /*
  lock(mlock);
  */
  strcpy(msg, "main after join 1");
  send(sync_out, msg);
  /*
  unlock(mlock);
  */
  join;
  /*
  lock(mlock);
  */
  strcpy(msg, "main after join 2");
  send(sync_out, msg);
  strcpy(msg, "main ending");
  send(sync_out, msg);
  /*
  msg[0] = '\0';
  send(sync_out, msg);
  unlock(mlock);
  */
  join;
}
