#include "frequency.hpp"
#include <algorithm>
#include <cmath>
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
std::vector<double> grid(double pole)
{
  std::vector<double> points;
  for (int j = 0; j <= 1800; ++j)
  {
    double w = std::pow(10., -2 + j / 360.);
    if (std::abs(w - pole) > .001 * pole)
    {
      points.push_back(w);
    }
  }
  if (pole > 0)
  {
    for (int i = 0; i < 80; ++i)
    {
      double delta = std::pow(10., -3 + 2. * i / 79);
      points.push_back(pole * (1 - delta));
      points.push_back(pole * (1 + delta));
    }
    std::sort(points.begin(), points.end());
  }
  return points;
}

void sweep(int i, Parameters p, std::string name)
{
  auto [k, t, a, b] = p;
  Link link = model(i, p);
  double pole = i == 7 ? 1 / std::sqrt(t) : 0.;
  std::ofstream out(name + ".csv");
  out << "omega,re,im,amplitude,db,phase\n" << std::setprecision(16);
  double error = 0;
  std::vector<double> omega, re, im, db, phase;
  for (double w : grid(pole))
  {
    Complex s(0, w), z = link.n(s) / link.d(s);
    error = std::max(error, std::abs(explicitValue(i, p, w) - z) / std::max(1., std::abs(z)));
    if (!omega.empty() && omega.back() < pole && w > pole)
    {
      out << '\n';
      for (auto v : {&omega, &re, &im, &db, &phase})
      {
        v->push_back(NAN);
      }
    }
    omega.push_back(w);
    re.push_back(z.real());
    im.push_back(z.imag());
    db.push_back(20 * std::log10(std::abs(z)));
    phase.push_back(i == 7 ? (w > pole ? -180. : 0.) : std::arg(z) * 180 / std::numbers::pi);
    out << w << ',' << re.back() << ',' << im.back() << ',' << std::abs(z) << ',' << db.back() << ',' << phase.back()
        << '\n';
  }
  if (!out || error > 1e-9)
  {
    throw std::runtime_error(name);
  }
  std::cout << name << " error " << error << " zero_dB" << link.crossings() << " corners";
  if (i == 5 || i == 6)
  {
    if (a >= 2 * b)
    {
      double delta = std::sqrt(a * a - 4 * b * b);
      std::cout << " " << (a - delta) / (2 * b * b) << " " << (a + delta) / (2 * b * b) << " width "
                << std::log10((a + delta) / (a - delta));
    }
    else
    {
      std::cout << " " << 1 / b;
    }
    double c = a / (2 * b * std::tan(std::numbers::pi / 10));
    std::cout << " phase_width " << 2 * std::asinh(c) / std::log(10.);
  }
  else if (i > 3)
  {
    std::cout << " " << (i == 7 ? pole : 1 / t);
  }
  std::cout << '\n';
#ifdef PLOTS
  auto fig = matplot::figure(true);
  fig->size(820, 920);
  matplot::subplot(3, 1, 0);
  matplot::plot(re, im, i == 3 ? "o" : "-");
  matplot::xlabel("Re W");
  matplot::ylabel("Im W");
  matplot::subplot(3, 1, 1);
  matplot::semilogx(omega, db);
  matplot::ylabel("L, dB");
  matplot::subplot(3, 1, 2);
  matplot::semilogx(omega, phase);
  matplot::ylabel("Phase, deg");
  matplot::xlabel("omega, rad/s");
  fig->save(name + ".svg");
#endif
}
}

int main()
{
  for (int n = 1; n <= 12; ++n)
  {
    int i = n == 12 ? 5 : n;
    std::string name = n == 12 ? "5a" : std::to_string(i);
    Parameters base{1.1, .2, n == 12 ? 1.2 : .3, .5};
    sweep(i, base, name);
    std::vector<int> indices{0};
    if (i == 5 || i == 6)
    {
      indices = {0, 2, 3};
    }
    else if (i >= 4)
    {
      indices.push_back(1);
    }
    for (int index : indices)
    {
      for (double scale : {.5, 2.})
      {
        Parameters p = base;
        p[index] *= scale;
        sweep(i, p, name + "_" + std::array{"K", "T", "T1", "T2"}[index] + (scale < 1 ? "_half" : "_double"));
      }
    }
  }
}
