#include "pid.hpp"
#include <algorithm>
#include <cmath>
#include <eigen3/Eigen/Eigenvalues>
#include <iostream>
#include <nlopt.hpp>
#include <numbers>
#include <numeric>
#include <stdexcept>

namespace
{
C eval(const Polynomial & p, C s)
{
  C value = 0;
  for (double a : p)
  {
    value = value * s + a;
  }
  return value;
}

Loop filtered(const std::vector<double> & g)
{
  constexpr double tau = .02;
  return {{g[2] + tau * g[0], g[0] + tau * g[1], g[1]}, {tau, 1 + 2.6 * tau, 2.6 + 1.25 * tau, 1.25 + .1 * tau, .1, 0}};
}

double cost(const std::vector<double> & g, std::vector<double> &, void *)
{
  Step step(filtered(g));
  double rightmost = step.modes.front().pole.real();
  for (const auto & mode : step.modes)
  {
    rightmost = std::max(rightmost, mode.pole.real());
  }
  if (rightmost >= 0)
  {
    return 100 + rightmost;
  }
  double late = 0, peak = 0;
  auto sample = [&](int from, int to, double dt)
  {
    for (int i = from; i <= to; ++i)
    {
      double t = i * dt, y = step.value(t);
      peak = std::max(peak, y - 1.085);
      if (t >= 2)
      {
        late = std::max(late, std::abs(y - 1));
      }
    }
  };
  sample(0, 200, .01);
  sample(101, 750, .02);
  sample(31, 200, .5);
  return late + 10 * peak * peak + .00002 * std::inner_product(g.begin(), g.end(), g.begin(), 0.);
}
}

Polynomial Loop::closed() const
{
  auto result = d;
  for (size_t i = 0; i < n.size(); ++i)
  {
    result[d.size() - n.size() + i] += n[i];
  }
  return result;
}

C Loop::value(double w) const
{
  return eval(n, {0, w}) / eval(d, {0, w});
}

Step::Step(const Loop & loop)
{
  auto d = loop.closed();
  final = loop.n.back() / d.back();
  int order = d.size() - 1;
  Eigen::MatrixXd companion = Eigen::MatrixXd::Zero(order, order);
  companion.diagonal(-1).setOnes();
  Polynomial derivative;
  for (int i = 0; i < order; ++i)
  {
    companion(0, i) = -d[i + 1] / d[0];
    derivative.push_back((order - i) * d[i]);
  }
  Eigen::EigenSolver<Eigen::MatrixXd> solver(companion, false);
  if (solver.info() != Eigen::Success)
  {
    throw std::runtime_error("poles");
  }
  for (C s : solver.eigenvalues())
  {
    modes.push_back({s, eval(loop.n, s) / (s * eval(derivative, s))});
  }
}

double Step::value(double t, bool derivative) const
{
  double y = derivative ? 0 : final;
  for (auto [p, r] : modes)
  {
    y += std::real(r * std::exp(p * t) * (derivative ? p : C(1)));
  }
  return y;
}

double Step::tail(double t) const
{
  double sum = 0;
  for (auto [p, r] : modes)
  {
    sum += std::abs(r) * std::exp(p.real() * t);
  }
  return sum;
}

Loop classical()
{
  double critical = 2.6 * 1.25 - .1, period = 2 * std::numbers::pi / std::sqrt(1.25), kp = .6 * critical;
  std::cout << "Kcr Tcr " << critical << " " << period << '\n';
  return {{kp * period / 8, kp, 2 * kp / period}, {1, 2.6, 1.25, .1, 0}};
}

Loop automatic()
{
  std::vector<double> gains{1.525, .3025, 2.6};
  double score = 0;
  for (auto algorithm : {nlopt::GN_DIRECT_L, nlopt::LN_NELDERMEAD})
  {
    nlopt::opt opt(algorithm, 3);
    opt.set_lower_bounds({.05, .005, .2});
    opt.set_upper_bounds({3., .6, 5.});
    opt.set_min_objective(cost, nullptr);
    opt.set_maxeval(algorithm == nlopt::GN_DIRECT_L ? 4500 : 1500);
    opt.set_xtol_rel(1e-10);
    auto status = opt.optimize(gains, score);
    std::cout << "status " << status << " calls " << opt.get_numevals() << " J " << score << '\n';
  }
  std::cout << "Kp Ki Kd " << gains[0] << " " << gains[1] << " " << gains[2] << '\n';
  return filtered(gains);
}
