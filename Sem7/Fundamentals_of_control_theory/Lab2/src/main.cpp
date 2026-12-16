#include <algorithm>
#include <array>
#include <boost/numeric/odeint/stepper/runge_kutta4.hpp>
#include <cmath>
#include <complex>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef PLOTS
#include <matplot/matplot.h>
#endif

namespace
{
using Full = std::array<double, 3>;
using Reduced = std::array<double, 2>;
void compare(std::string mode)
{
  const bool impulse = mode == "impulse";
  auto input = [&](double t) { return impulse ? 0. : (mode == "step" ? 1. : std::sin(t)); };
  auto original = [&](const Full & x, Full & dx, double t)
  {
    double v = (x[0] - 5 * x[1]) / 3, e = input(t) - v;
    dx = {e - x[0], x[2], e - 2 * x[1] - 3 * x[2]};
  };
  auto equivalent = [&](const Reduced & x, Reduced & dx, double t)
  { dx = {x[1], (input(t) - 10 * x[1] - 3 * x[0]) / 3}; };
  Full x = impulse ? Full{1, 0, 1} : Full{};
  Reduced z = impulse ? Reduced{0, 1. / 3} : Reduced{};
  boost::numeric::odeint::runge_kutta4<Full> first;
  boost::numeric::odeint::runge_kutta4<Reduced> second;
  std::ofstream out(mode + ".csv");
  out << "time,original,reduced\n" << std::setprecision(16);
  double error = 0;
  std::vector<double> time, y, yr;
  for (int i = 0; i <= 4000; ++i)
  {
    double t = i * .005;
    time.push_back(t);
    y.push_back((2 * x[0] + 5 * x[1]) / 3);
    yr.push_back(9 * z[0] + 2 * z[1]);
    error = std::max(error, std::abs(y.back() - yr.back()));
    out << t << ',' << y.back() << ',' << yr.back() << '\n';
    first.do_step(original, x, t, .005);
    second.do_step(equivalent, z, t, .005);
  }
  std::cout << mode << " max error " << error << '\n';
  if (!out || error > 1e-9)
  {
    throw std::runtime_error(mode);
  }
#ifdef PLOTS
  auto fig = matplot::figure(true);
  matplot::plot(time, y, "-", time, yr, "--");
  matplot::legend({"Original", "Reduced"});
  matplot::xlabel("t, s");
  matplot::ylabel(impulse ? "w, 1/s" : "y");
  fig->save(mode + ".svg");
#endif
}
}

int main()
{
  for (int i = 0; i < 1000; ++i)
  {
    std::complex<double> s(0, i * .01);
    auto w1 = 1. / (s + 1.), w3 = 5. / (s * s + 3. * s + 2.);
    if (std::abs((2. * w1 + w3) / (3. + w1 - w3) - (2. * s + 9.) / (3. * s * s + 10. * s + 3.)) > 1e-12)
    {
      throw std::runtime_error("transfer");
    }
  }
  for (auto mode : {"step", "impulse", "sine"})
  {
    compare(mode);
  }
}
