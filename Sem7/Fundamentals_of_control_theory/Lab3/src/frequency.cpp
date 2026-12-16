#include "frequency.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>
Complex Polynomial::operator()(Complex s) const
{
  return (c2 * s + c1) * s + c0;
}

Link model(int i, Parameters p)
{
  auto [k, t, a, b] = p;
  switch (i)
  {
    case 1:
      return {{k}, {0, 1}};
    case 2:
      return {{0, k}, {1}};
    case 3:
      return {{k}, {1}};
    case 4:
      return {{k}, {1, t}};
    case 5:
    case 6:
      return {{k}, {1, a, b * b}};
    case 7:
      return {{k}, {1, 0, t}};
    case 8:
      return {{k}, {0, 1, t}};
    case 9:
      return {{0, k}, {1, t}};
    case 10:
      return {{k, k * t}, {1}};
    case 11:
      return {{k, k * t}, {0, 1}};
    default:
      throw std::invalid_argument("link");
  }
}

Complex explicitValue(int i, Parameters p, double w)
{
  auto [k, t, a, b] = p;
  double u = t * w, q = 1 + u * u, x = 1 - b * b * w * w, y = a * w;
  switch (i)
  {
    case 1:
      return {0, -k / w};
    case 2:
      return {0, k * w};
    case 3:
      return k;
    case 4:
      return k * Complex(1, -u) / q;
    case 5:
    case 6:
      return k * Complex(x, -y) / (x * x + y * y);
    case 7:
      return k / (1 - t * w * w);
    case 8:
      return k * Complex(-u, -1) / (w * q);
    case 9:
      return k * w * Complex(u, 1) / q;
    case 10:
      return k * Complex(1, u);
    case 11:
      return {k * t, -k / w};
    default:
      throw std::invalid_argument("link");
  }
}

std::string Link::crossings() const
{
  auto linear = [](Polynomial p) { return p.c1 * p.c1 - 2 * p.c0 * p.c2; };
  double a = n.c2 * n.c2 - d.c2 * d.c2, b = linear(n) - linear(d), c = n.c0 * n.c0 - d.c0 * d.c0;
  std::ostringstream result;
  auto add = [&](double x)
  {
    if (x > 0)
    {
      result << " " << std::sqrt(x);
    }
  };
  if (a == 0)
  {
    if (b == 0)
    {
      return c == 0 ? " all" : " none";
    }
    add(-c / b);
  }
  else if (b * b >= 4 * a * c)
  {
    double x = -b / (2 * a), dx = std::sqrt(b * b - 4 * a * c) / (2 * std::abs(a));
    add(x - dx);
    if (dx > 0)
    {
      add(x + dx);
    }
  }
  return result.str().empty() ? " none" : result.str();
}
