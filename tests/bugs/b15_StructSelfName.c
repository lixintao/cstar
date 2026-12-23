/* Issue 30: "typedef struct qel { struct qel *next; ... } qel;" (struct tag and typedef
   name share a spelling).
   EXPECT: queue 3 */
#include <stdlib.h>
typedef struct qel {
  struct qel *next;
  int v;
} qel;
qel *h, *t;
int i, c;
main() {
  h = NULL;
  for (i = 0; i < 3; i++) { t = (qel *) malloc(sizeof(qel)); t->v = i; t->next = h; h = t; }
  c = 0; for (t = h; t != NULL; t = t->next) c++;
  cout << "queue " << c << endl;
}
