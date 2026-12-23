#include <stdio.h>

int
input ()
{
  int x;
  printf ("Input: ");
  scanf ("%d", &x);
  return x;
}

void
output (int x)
{
  printf ("Output: %d\n", x);
}