#include "responses.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <stdexcept>
#ifdef PLOTS
#include <matplot/matplot.h>
#endif

void check(Link link, std::string name, int count = 2001)
{
  auto model = simulate(link, count);
  std::ofstream out(name + ".csv");
  out << "time,h,w,h_model,w_model,h_delta,w_delta,w_delta_prime\n" << std::setprecision(16);
  double dh = 0, dw = 0;
  std::vector<double> time, h, w;
  for (int j = 0; j < count; ++j)
  {
    double t = j * .005;
    auto ref = analytical(link, t);
    auto y = model[j];
    if (link.k != 1.1)
    {
      Link base = link;
      base.k = 1.1;
      auto normal = analytical(base, t);
      double factor = link.k / base.k;
      if (std::abs(y.h - factor * normal.h) > 1e-9 || std::abs(y.w - factor * normal.w) > 1e-9)
      {
        throw std::runtime_error("gain scaling");
      }
    }
    dh = std::max(dh, std::abs(ref.h - y.h));
    dw = std::max(dw, std::abs(ref.w - y.w));
    out << t << ',' << ref.h << ',' << ref.w << ',' << y.h << ',' << y.w;
    for (int p = 0; p < 3; ++p)
    {
      if (std::abs(ref.singular[p] - y.singular[p]) > 1e-10)
      {
        throw std::runtime_error("impulse coefficient");
      }
      out << ',' << y.singular[p];
    }
    out << '\n';
    time.push_back(t);
    h.push_back(y.h);
    w.push_back(y.w);
  }
  if (!out || std::max(dh, dw) > 1e-8)
  {
    throw std::runtime_error(name);
  }
  std::cout << name << " " << dh << " " << dw << '\n';
#ifdef PLOTS
  auto fig = matplot::figure(true);
  matplot::subplot(2, 1, 0);
  matplot::plot(time, h);
  matplot::ylabel("h(t)");
  matplot::subplot(2, 1, 1);
  matplot::plot(time, w);
  matplot::ylabel("w regular, 1/s");
  matplot::xlabel("t, s");
  fig->save(name + ".svg");
#endif
}

int main()
{
  std::cout << std::setprecision(8) << "mode max_error_h max_error_w\n";
  for (int i = 1; i <= 12; ++i)
  {
    Link base = i == 12 ? Link{5, 1.1, .2, 1.2} : Link{i};
    std::string name = i == 12 ? "5a" : std::to_string(i);
    check(base, name);
    for (double gain : {.55, 2.2})
    {
      Link variant = base;
      variant.k = gain;
      check(variant, name + (gain < 1 ? "_half" : "_double"));
    }
  }
  for (double t : {.04, .1, .2, .4, 1.})
  {
    check({4, 1.1, t}, "T" + std::to_string(t));
    std::cout << "T " << t << " t95 " << t * std::log(20.) << " slope " << 1.1 / t << '\n';
  }
  for (double a : {.3, .15, .075, 0.})
  {
    check({6, 1.1, .2, a}, "T1_" + std::to_string(a), 12001);
    double beta = std::sqrt(4 - 4 * a * a), peak = std::numbers::pi / beta;
    std::cout << "T1 " << a << " peak_time " << peak << " overshoot " << 100 * std::exp(-2 * a * peak) << " envelope "
              << (a == 0 ? INFINITY : std::log(40 / beta) / (2 * a)) << '\n';
  }
}
