/* A small library of C* functions, included by inc_quoted.c with #include "inc_library.inc". */
int twice(int x)
{
  return 2 * x;
}
float average(float *a, int n)
{
  float s;
  int i;
  s = 0.0;
  for (i = 0; i < n; i++)
    s = s + a[i];
  return s / n;
}
