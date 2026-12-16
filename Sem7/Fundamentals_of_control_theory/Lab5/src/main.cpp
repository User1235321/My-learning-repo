#include "correction.hpp"
#include <iomanip>
#include <iostream>

int main()
{
  std::cout << std::setprecision(12);
  auto design = synthesize();
  frequency(design);
  step(design);
}
