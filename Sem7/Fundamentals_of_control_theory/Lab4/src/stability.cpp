#include "stability.hpp"
#include <algorithm>
#include <array>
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
constexpr double pi = std::numbers::pi;
C denominator(C s, double a)
{
  return ((8. * s + 4.) * s + 2.) * s + a;
}

void plotCurve(const std::vector<double> & x, const std::vector<double> & y, std::string file, std::string horizontal,
               std::string vertical)
{
#ifdef PLOTS
  auto f = matplot::figure(true);
  matplot::plot(x, y);
  matplot::xlabel(horizontal);
  matplot::ylabel(vertical);
  if (file == "nyquist")
  {
    matplot::hold(true);
    matplot::plot(std::vector<double>{-1}, std::vector<double>{0}, "rx");
  }
  f->save(file + ".svg");
#else
  (void)x;
  (void)y;
  (void)file;
  (void)horizontal;
  (void)vertical;
#endif
}
}

void nyquist(double epsilon, double radius)
{
  std::vector<double> x, y;
  std::ofstream out("nyquist_" + std::to_string(epsilon) + ".csv");
  out << "segment,s_re,s_im,re,im\n" << std::setprecision(16);
  C prev{};
  double angle = 0;
  int segment = 0;
  auto path = [&](int size, auto point)
  {
    ++segment;
    for (int j = 0; j <= size; ++j)
    {
      C s = point(double(j) / size), w = 1. / denominator(s, 1);
      if (!x.empty())
      {
        angle += std::arg((1. + w) / prev);
      }
      prev = 1. + w;
      x.push_back(w.real());
      y.push_back(w.imag());
      out << segment << ',' << s.real() << ',' << s.imag() << ',' << w.real() << ',' << w.imag() << '\n';
    }
  };
  auto line = [&](double a, double b) { path(5000, [=](double u) { return C(0, std::lerp(a, b, u)); }); };
  auto bypass = [&](double p) { path(3000, [=](double u) { return C(0, p) + std::polar(epsilon, pi * (u - .5)); }); };
  line(-radius, -.5 - epsilon);
  bypass(-.5);
  line(-.5 + epsilon, .5 - epsilon);
  bypass(.5);
  line(.5 + epsilon, radius);
  path(5000, [=](double u) { return std::polar(radius, pi * (.5 - u)); });
  double winding = angle / (2 * pi);
  std::cout << "epsilon " << epsilon << " R " << radius << " winding " << winding << '\n';
  if (!out || std::abs(winding + 2) > 1e-8)
  {
    throw std::runtime_error("winding");
  }
  if (epsilon == .01)
  {
    plotCurve(x, y, "nyquist", "Re W", "Im W");
  }
}

void mikhailov()
{
  C prev = 2.;
  double angle = 0;
  std::vector<double> x, y;
  std::ofstream out("mikhailov.csv");
  out << "omega,re,im,angle\n" << std::setprecision(16);
  for (int j = 0; j <= 10000; ++j)
  {
    double w = j * .002;
    C z = denominator({0, w}, 2);
    angle += std::arg(z / prev);
    prev = z;
    x.push_back(z.real());
    y.push_back(z.imag());
    out << w << ',' << z.real() << ',' << z.imag() << ',' << angle << '\n';
  }
  std::cout << "Mikhailov angle at 20 rad/s " << angle << '\n';
  if (!out || std::abs(angle + pi / 2) > .03)
  {
    throw std::runtime_error("angle");
  }
  plotCurve(x, y, "mikhailov", "Re D", "Im D");
}

void response(bool closed)
{
  std::string name = closed ? "closed" : "open";
  double a = closed ? 2 : 1, delta = 4 * 2 - 8 * a;
  double lo = -1, hi = 0;
  for (int i = 0; i < 60; ++i)
  {
    double mid = (lo + hi) / 2;
    if (denominator(mid, a).real() > 0)
    {
      hi = mid;
    }
    else
    {
      lo = mid;
    }
  }
  double p = (lo + hi) / 2, u = (-.5 - p) / 2, v = std::sqrt(-a / (8 * p) - u * u);
  std::cout << name << " Hurwitz " << 4 << " " << delta << " " << a * delta << " poles " << p << " " << u << " +/- j"
            << v << '\n';
  using State = std::array<double, 3>;
  State x{};
  auto rhs = [a](const State & z, State & dz, double) { dz = {z[1], z[2], (1 - a * z[0] - 2 * z[1] - 4 * z[2]) / 8}; };
  boost::numeric::odeint::runge_kutta_cash_karp54<State> solver;
  std::ofstream out(name + ".csv");
  out << "time,numeric,modal\n" << std::setprecision(16);
  double absError = 0, scaled = 0;
  std::vector<double> time, y;
  for (int i = 0; i <= 10000; ++i)
  {
    double t = i * .01, h = 1 / a;
    for (C s : {C(p), C(u, v), C(u, -v)})
    {
      h += std::real(std::exp(s * t) / (s * (24. * s * s + 8. * s + 2.)));
    }
    double err = std::abs(h - x[0]);
    absError = std::max(absError, err);
    scaled = std::max(scaled, err / std::max(1., std::abs(h)));
    time.push_back(t);
    y.push_back(x[0]);
    out << t << ',' << x[0] << ',' << h << '\n';
    solver.do_step(rhs, x, t, .01);
  }
  std::cout << name << " errors " << absError << " " << scaled << " range " << *std::min_element(y.begin(), y.end())
            << " " << *std::max_element(y.begin(), y.end()) << " last " << y.back() << '\n';
  if (!out || scaled > 1e-8 || (closed ? u <= 0 : std::abs(u) > 1e-12))
  {
    throw std::runtime_error(name);
  }
  plotCurve(time, y, name, "t, s", "y");
}
