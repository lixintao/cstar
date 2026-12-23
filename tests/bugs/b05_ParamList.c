/* Textbook Section 2.5 writes "void VectorProduct(int i,j)": a parameter declaration
   may list several names after one type.
   EXPECT: product 13 */
int r;
void Mult(int i,j,k, float x,y) { r = i * j * k; if (x < y) r = r + 1; }
main() { Mult(2, 3, 2, 1.0, 2.0); cout << "product " << r << endl; }
