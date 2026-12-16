#include "stability.hpp"
#include <initializer_list>

int main()
{
  for (double eps : {.02, .01, .005})
  {
    nyquist(eps, 1 / eps);
  }
  mikhailov();
  response(false);
  response(true);
}
