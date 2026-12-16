#include "correction.hpp"
#include <algorithm>
#include <array>
#include <boost/math/tools/roots.hpp>
#include <boost/numeric/odeint/stepper/runge_kutta_cash_karp54.hpp>
#include <cmath>
#include <complex>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <vector>
#ifdef PLOTS
#include <matplot/matplot.h>
#endif

namespace
{
using C = std::complex<double>;
double solve(auto f, double l, double r)
{
  auto bounds = boost::math::tools::bisect(f, l, r, boost::math::tools::eps_tolerance<double>(48));
  return (bounds.first + bounds.second) / 2;
}

double resonantX(double z)
{
  double d = 4 * z * z - 2;
  return (std::sqrt((9 + d) * (9 + d) - 3 * (9 * d + 1)) - 9 - d) / 3;
}

double peak(double z)
{
  double x = resonantX(z);
  return 1 / std::sqrt((1 + x / 9) * ((1 - x) * (1 - x) + 4 * z * z * x));
}

C plant(C s)
{
  return 300. / (s * (.2 * s + 1.) * (.01 * s + 1.));
}
}

Design synthesize()
{
  double z = solve([](double u) { return peak(u) - 1.3; }, .25, .6);
  double b0 = 3 + 2 * z, c0 = 1 + 6 * z;
  double v = solve([=](double x) { return x * x * ((c0 - x * x) * (c0 - x * x) + b0 * b0 * x * x) - 9; }, .01, 3);
  double wn = 5 / v, b = b0 * wn, c = c0 * wn * wn, n = 3 * wn * wn * wn;
  double f = std::sqrt(b * b - 4 * c);
  std::cout << "z wn b c N " << z << " " << wn << " " << b << " " << c << " " << n << "\nM w_peak " << peak(z) << " "
            << wn * std::sqrt(resonantX(z)) << "\ncontroller numerator " << n / 300 * .002 << " " << n / 300 * .21
            << " " << n / 300 << '\n';
  if (!(b * c > n && std::abs(peak(z) - 1.3) < 1e-8))
  {
    throw std::runtime_error("design");
  }
  return {z, wn, b, c, n, (b - f) / 2, (b + f) / 2};
}

void frequency(Design d)
{
  auto [z, wn, b, c, n, p1, p2] = d;
  auto db = [](double x) { return 20 * std::log10(x); };
  double original = solve([](double w) { return std::abs(plant({0, w})) - 1; }, .01, 1000);
  std::cout << "initial crossover " << original << " corners " << p1 << " " << p2 << " margin "
            << 90 - (std::atan(5 / p1) + std::atan(5 / p2)) * 180 / std::numbers::pi << '\n';
  std::ofstream out("frequency.csv");
  out << "omega,orig_re,orig_im,desired_re,desired_im,corrector_re,corrector_im,asym_orig,asym_desired,asym_corrector,"
         "closed0_re,closed0_im,closed_re,closed_im\n"
      << std::setprecision(16);
  std::vector<double> omega, initial, desired, correction;
  for (int i = 0; i <= 3000; ++i)
  {
    double w = std::pow(10., i * .002 - 2);
    C s(0, w), base = plant(s), target = n / (s * (s * s + b * s + c)),
               controller = n / 300 * (.002 * s * s + .21 * s + 1.) / (s * s + b * s + c);
    auto bend = [w](double p) { return std::max(1., w / p); };
    double a0 = db(300 / w / bend(5) / bend(100)), ad = db(n / c / w / bend(p1) / bend(p2)), ac = ad - a0;
    double direct = db(n / (300 * c) * bend(5) * bend(100) / bend(p1) / bend(p2));
    if (std::abs(ac - direct) > 1e-9 || std::abs(base * controller - target) > 1e-10 * std::max(1., std::abs(target)))
    {
      throw std::runtime_error("frequency");
    }
    C y0 = base / (1. + base), y = target / (1. + target);
    out << w << ',' << base.real() << ',' << base.imag() << ',' << target.real() << ',' << target.imag() << ','
        << controller.real() << ',' << controller.imag() << ',' << a0 << ',' << ad << ',' << ac << ',' << y0.real()
        << ',' << y0.imag() << ',' << y.real() << ',' << y.imag() << '\n';
    omega.push_back(w);
    initial.push_back(a0);
    desired.push_back(ad);
    correction.push_back(ac);
  }
  if (!out)
  {
    throw std::runtime_error("frequency file");
  }
#ifdef PLOTS
  auto fig = matplot::figure(true);
  matplot::semilogx(omega, initial, omega, desired, omega, correction);
  matplot::legend({"Original", "Desired", "Corrector"});
  matplot::xlabel("omega, rad/s");
  matplot::ylabel("L, dB");
  fig->save("asym.svg");
#endif
}

void step(Design d)
{
  auto [z, wn, b, c, n, p1, p2] = d;
  using State = std::array<double, 8>;
  auto dynamics = [=](const State & x, State & dx, double)
  {
    double accel = 1 - x[0] - c * x[3] - b * x[4];
    double control = n / 300 * (x[3] + .21 * x[4] + .002 * accel);
    dx = {x[1], x[2], (300 * control - x[1] - .21 * x[2]) / .002, x[4], accel,
          x[6], x[7], n * (1 - x[5]) - c * x[6] - b * x[7]};
  };
  C pole(-z * wn, wn * std::sqrt(1 - z * z));
  auto modal = [&](double t, bool derivative = false)
  {
    double h = derivative ? 0 : 1;
    for (C p : {C(-3 * wn), pole, std::conj(pole)})
    {
      C r = n / (p * (3. * p * p + 2. * b * p + c));
      h += std::real(r * std::exp(p * t) * (derivative ? p : C(1)));
    }
    return h;
  };
  std::ofstream out("corrected.csv"), raw("initial.csv");
  out << "time,modal,full,reduced\n" << std::setprecision(16);
  raw << "time,y\n" << std::setprecision(16);
  State x{};
  std::array<double, 3> u{};
  boost::numeric::odeint::runge_kutta_cash_karp54<State> solver;
  boost::numeric::odeint::runge_kutta_cash_karp54<decltype(u)> initial;
  auto before = [](const auto & a, auto & da, double)
  { da = {a[1], a[2], (300 * (1 - a[0]) - a[1] - .21 * a[2]) / .002}; };
  double err = 0, reduced = 0, settling = 0, top = 1, at = 0;
  std::vector<double> time, y, shortTime, uncontrolled;
  for (int i = 0; i <= 12000; ++i)
  {
    double t = i * .001, ref = modal(t);
    if (i <= 5000)
    {
      raw << t << ',' << u[0] << '\n';
      shortTime.push_back(t);
      uncontrolled.push_back(u[0]);
      initial.do_step(before, u, t, .001);
    }
    time.push_back(t);
    y.push_back(x[0]);
    out << t << ',' << ref << ',' << x[0] << ',' << x[5] << '\n';
    err = std::max(err, std::abs(x[0] - ref));
    reduced = std::max(reduced, std::abs(x[5] - ref));
    if (i > 0)
    {
      double a = (i - 1) * .001;
      if (modal(a, true) > 0 && modal(t, true) <= 0)
      {
        double pt = solve([&](double s) { return modal(s, true); }, a, t);
        if (modal(pt) > top)
        {
          top = modal(pt);
          at = pt;
        }
      }
      for (double level : {.98, 1.02})
      {
        if ((modal(a) - level) * (ref - level) <= 0)
        {
          settling = solve([&](double s) { return modal(s) - level; }, a, t);
        }
      }
    }
    solver.do_step(dynamics, x, t, .001);
  }
  std::cout << "peak time overshoot settling " << at << " " << 100 * (top - 1) << " " << settling << " errors " << err
            << " " << reduced << '\n';
  if (!out || !raw || !(top <= 1.27 && settling > 0 && err < 1e-8 && reduced < 1e-8))
  {
    throw std::runtime_error("step");
  }
#ifdef PLOTS
  auto fig = matplot::figure(true);
  matplot::subplot(2, 1, 0);
  matplot::plot(shortTime, uncontrolled);
  matplot::ylabel("Original");
  matplot::subplot(2, 1, 1);
  matplot::plot(time, y);
  matplot::ylabel("Corrected");
  matplot::xlabel("t, s");
  fig->save("steps.svg");
#endif
}
