/* sizeof (a C* keyword in Appendix B.8) and casts written with "struct tag *".
   sizeof counts storage cells, the unit of malloc.
   EXPECT: sizes 1 1 3 10 30 3
   EXPECT: list 1.000000 2.000000 3.000000 */
#include <stdlib.h>
struct element { float data; int k; struct element *next; };
typedef struct element elt;
struct element *p, *head;
int a[10];
float m[3][10];
int i;
main() {
  cout << "sizes " << sizeof(int) << " " << sizeof(float) << " " << sizeof(struct element)
       << " " << sizeof(a) << " " << sizeof(m) << " " << sizeof(elt) << endl;
  head = NULL;
  for (i = 3; i >= 1; i--) {
    p = (struct element *) malloc(sizeof(struct element));
    p->data = i; p->next = head; head = p;
  }
  cout << "list";
  for (p = head; p != NULL; p = p->next) cout << " " << p->data;
  cout << endl;
}
