#include "responses.hpp"
#include <boost/numeric/odeint/stepper/runge_kutta_cash_karp54.hpp>
#include <cmath>
#include <stdexcept>

Response analytical(Link link, double x)
{
  auto [i, k, t, a, b] = link;
  double e = std::exp(-x / t);
  switch (i)
  {
    case 1:
      return {k * x, k};
    case 2:
      return {0, 0, {k, 0, k}};
    case 3:
      return {k, 0, {0, k, 0}};
    case 4:
      return {k * (1 - e), k * e / t};
    case 5:
    case 6:
    {
      double alpha = a / (2 * b * b), v = 1 / (b * b) - alpha * alpha, f = std::exp(-alpha * x);
      double beta = std::sqrt(std::abs(v));
      double c = v < 0 ? std::cosh(beta * x) : std::cos(beta * x);
      double s = beta == 0 ? x : (v < 0 ? std::sinh(beta * x) : std::sin(beta * x)) / beta;
      return {k * (1 - f * (c + alpha * s)), k * f * s / (b * b)};
    }
    case 7:
      return {k * (1 - std::cos(x / std::sqrt(t))), k * std::sin(x / std::sqrt(t)) / std::sqrt(t)};
    case 8:
      return {k * (x - t + t * e), k * (1 - e)};
    case 9:
      return {k * e / t, -k * e / (t * t), {0, k / t, 0}};
    case 10:
      return {k, 0, {k * t, k, k * t}};
    case 11:
      return {k * (x + t), k, {0, k * t, 0}};
    default:
      throw std::invalid_argument("link");
  }
}

namespace
{
using Poly = std::vector<double>;
struct Transfer
{
    Poly num, den;
};
Transfer model(Link link)
{
  auto [i, k, t, a, b] = link;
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

struct Signal
{
    Poly regular;
    std::array<double, 2> impulses{};
};
Signal inverse(Transfer f, int count)
{
  Signal y{Poly(count)};
  auto & [n, d] = f;
  while (n.size() >= d.size())
  {
    int power = n.size() - d.size();
    double q = n.back() / d.back();
    y.impulses.at(power) = q;
    for (size_t j = 0; j < d.size(); ++j)
    {
      n[power + j] -= q * d[j];
    }
    n.pop_back();
  }
  if (n.empty())
  {
    return y;
  }
  using State = std::array<double, 3>;
  State x{};
  int order = d.size() - 1;
  x[order - 1] = 1 / d.back();
  auto rhs = [&](const State & u, State & du, double)
  {
    du = {};
    for (int j = 0; j < order; ++j)
    {
      if (j + 1 < order)
      {
        du[j] = u[j + 1];
      }
      du[order - 1] -= d[j] * u[j] / d.back();
    }
  };
  boost::numeric::odeint::runge_kutta_cash_karp54<State> solver;
  for (double & value : y.regular)
  {
    for (size_t j = 0; j < n.size(); ++j)
    {
      value += n[j] * x[j];
    }
    for (int j = 0; j < 5; ++j)
    {
      solver.do_step(rhs, x, 0., .001);
    }
  }
  return y;
}
}

std::vector<Response> simulate(Link link, int count)
{
  auto f = model(link);
  auto w = inverse(f, count);
  f.den.insert(f.den.begin(), 0.);
  auto h = inverse(f, count);
  std::vector<Response> result;
  for (int i = 0; i < count; ++i)
  {
    result.push_back({h.regular[i], w.regular[i], {h.impulses[0], w.impulses[0], w.impulses[1]}});
  }
  return result;
}
