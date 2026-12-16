#include "pid.hpp"
#include <algorithm>
#include <array>
#include <boost/math/tools/roots.hpp>
#include <boost/numeric/odeint/stepper/runge_kutta_cash_karp54.hpp>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#ifdef PLOTS
#include <matplot/matplot.h>
#endif

namespace
{
double root(auto f, double a, double b)
{
  auto bounds = boost::math::tools::bisect(f, a, b, boost::math::tools::eps_tolerance<double>(48));
  return (bounds.first + bounds.second) / 2;
}

void margins(const Loop & l, std::string name)
{
  std::ofstream out(name + "_bode.csv");
  out << "omega,db,phase\n" << std::setprecision(16);
  double last = 1e-5, phase = std::arg(l.value(last));
  auto db = [&](double w) { return 20 * std::log10(std::abs(l.value(w))); };
  auto imag = [&](double w) { return l.value(w).imag(); };
  bool finite = false;
  for (int i = 1; i <= 11000; ++i)
  {
    double w = std::pow(10., i * .001 - 5);
    if (db(last) * db(w) <= 0)
    {
      double wc = root(db, last, w);
      std::cout << "wc PM " << wc << " "
                << 180 + (phase + std::arg(l.value(wc) / l.value(last))) * 180 / std::numbers::pi << '\n';
    }
    if (imag(last) * imag(w) <= 0)
    {
      double wp = root(imag, last, w);
      if (l.value(wp).real() < 0)
      {
        finite = true;
        std::cout << "wp GM " << wp << " " << -db(wp) << '\n';
      }
    }
    phase += std::arg(l.value(w) / l.value(last));
    out << w << ',' << db(w) << ',' << phase * 180 / std::numbers::pi << '\n';
    last = w;
  }
  if (!finite)
  {
    std::cout << "GM inf\n";
  }
  if (!out)
  {
    throw std::runtime_error("frequency file");
  }
}

void quality(const Step & step, bool tuned)
{
  double horizon = 10, peak = step.final, settling = 0;
  for (auto [p, r] : step.modes)
  {
    std::cout << "pole " << p << '\n';
    if (!(p.real() < 0))
    {
      throw std::runtime_error("unstable");
    }
  }
  while (step.tail(horizon) > 1e-5 * step.final)
  {
    horizon *= 2;
  }
  auto slope = [&](double t) { return step.value(t, true); };
  for (int i = 1; i <= horizon * 200; ++i)
  {
    double a = (i - 1) * .005, b = i * .005;
    if (slope(a) > 0 && slope(b) <= 0)
    {
      peak = std::max(peak, step.value(root(slope, a, b)));
    }
    for (double level : {.98 * step.final, 1.02 * step.final})
    {
      auto diff = [&](double t) { return step.value(t) - level; };
      if (diff(a) * diff(b) <= 0)
      {
        settling = root(diff, a, b);
      }
    }
  }
  double overshoot = 100 * (peak / step.final - 1);
  std::cout << "final error overshoot settling horizon tail " << step.final << " " << 1 - step.final << " " << overshoot
            << " " << settling << " " << horizon << " " << step.tail(horizon) << '\n';
  if (tuned && !(overshoot <= 10 && settling > 0 && settling <= 2))
  {
    throw std::runtime_error("quality");
  }
}

std::vector<double> simulate(const Loop & l, std::string name)
{
  Step step(l);
  std::cout << name << " numerator";
  for (double a : l.n)
  {
    std::cout << " " << a;
  }
  std::cout << " denominator";
  auto d = l.closed();
  for (double a : d)
  {
    std::cout << " " << a;
  }
  std::cout << '\n';
  quality(step, name == "auto");
  margins(l, name);
  using State = std::array<double, 5>;
  State x{};
  int order = d.size() - 1;
  auto rhs = [&](const State & u, State & du, double)
  {
    du = {};
    double last = 1;
    for (int j = 0; j < order; ++j)
    {
      if (j + 1 < order)
      {
        du[j] = u[j + 1];
      }
      last -= d[order - j] * u[j];
    }
    du[order - 1] = last / d[0];
  };
  boost::numeric::odeint::runge_kutta_cash_karp54<State> solver;
  double error = 0;
  std::vector<double> values;
  for (int i = 0; i <= 12000; ++i)
  {
    double y = 0;
    for (size_t j = 0; j < l.n.size(); ++j)
    {
      y += l.n[l.n.size() - 1 - j] * x[j];
    }
    values.push_back(y);
    error = std::max(error, std::abs(y - step.value(i * .005)));
    for (int j = 0; j < 5; ++j)
    {
      solver.do_step(rhs, x, 0., .001);
    }
  }
  std::cout << "max error " << error << '\n';
  if (!(error <= 1e-7))
  {
    throw std::runtime_error("step");
  }
  return values;
}
}

int main()
{
  std::cout << std::setprecision(12);
  auto base = simulate({{1}, {1, 2.6, 1.25, .1}}, "base");
  auto zn = simulate(classical(), "zn");
  auto tuned = simulate(automatic(), "auto");
  std::ofstream out("steps.csv");
  out << "time,base,zn,auto\n" << std::setprecision(16);
  std::vector<double> time;
  for (size_t i = 0; i < base.size(); ++i)
  {
    time.push_back(i * .005);
    out << time.back() << ',' << base[i] << ',' << zn[i] << ',' << tuned[i] << '\n';
  }
  if (!out)
  {
    throw std::runtime_error("steps file");
  }
#ifdef PLOTS
  auto fig = matplot::figure(true);
  matplot::plot(time, base, time, zn, time, tuned);
  matplot::legend({"Base", "ZN", "NLopt"});
  matplot::xlabel("t, s");
  matplot::ylabel("y");
  fig->save("pid.svg");
#endif
}
