/* From Dan Evans' C* regression tests (github.com/dde/cstar, test/tx9.c, MIT licence): nested function calls (Dan Evans' NCFB tests, release 2.25).
   EXPECT: main start received ABCD received EFGH received IJKL received MNOP process end last */
#include <string.h>
#define MSGLN 20;
/*
int stream ist;
*/
typedef char msg_t[MSGLN];
msg_t stream ist;

void strout(char *str)
{
  int i;
  char *cp;
  i = 0;
  cp = str;
  while (*cp != '\0')
  {
    cout << *cp; 
    cp = str + ++i;
  }
}
void rcvr()
{
  msg_t omsg;
  RECV(ist, omsg);
  while ('\0' != omsg[0])
  {
    cout << "received ";
    strout(&omsg[0]);
    cout << endl;
    RECV(ist, omsg);
  }
  cout << "process end" << endl;
  cout << "last " << omsg[0] << omsg[1] << omsg[2] << omsg[3] << endl;
}

int main() {
  int imsg;
  msg_t msg;
  char *str[4];
  cout << "main start" << endl;
  str[0] = "ABCD";
  str[1] = "EFGH";
  str[2] = "IJKL";
  str[3] = "MNOP";
  fork rcvr();
  for (imsg = 0; imsg < 4; ++imsg)
  {
    strcpy(msg, str[imsg]);
    SEND(ist, msg);
  }
  msg[0] = '\0';
  SEND(ist, msg);
  join;
  cout << "main end" << endl;
  return 0;
}
