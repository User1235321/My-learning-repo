#include "state_space.hpp"
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#ifdef PLOTS
#include <matplot/matplot.h>
#endif

int main()
{
  Model base{Matrix{{0, 2}, {-10, -2}}, {1, 1}, {5, 0}};
  Model controllable{Matrix{{0, 1}, {-20, -2}}, {0, 1}, {20, 5}};
  Model observable{controllable.a.transpose(), controllable.c.transpose(), controllable.b.transpose()};
  auto q = base.reach(), o = base.observe();
  for (auto m : {q, o})
  {
    std::cout << m << "\ndet " << m.determinant() << " rank " << m.fullPivLu().rank() << '\n';
    if (m.fullPivLu().rank() != 2)
    {
      throw std::runtime_error("rank");
    }
  }
  std::array<Matrix, 4> transforms{Matrix::Identity(), Matrix{{.5, 0}, {6, 2}}, q * controllable.reach().inverse(),
                                   o.inverse() * observable.observe()};
  std::array<std::vector<Sample>, 4> results;
  for (int j = 0; j < 4; ++j)
  {
    Model m = base.transform(transforms[j]);
    std::cout << "M\n"
              << transforms[j] << "\nA\n"
              << m.a << "\nB\n"
              << m.b << "\nC\n"
              << m.c << "\ntransfer error " << m.transferError() << '\n';
    if (m.transferError() > 1e-10)
    {
      throw std::runtime_error("transfer");
    }
    if (j >= 2)
    {
      auto expected = j == 2 ? controllable : observable;
      if (!expected.a.isApprox(m.a) || !expected.b.isApprox(m.b) || !expected.c.isApprox(m.c))
      {
        throw std::runtime_error("form");
      }
    }
    results[j] = integrate(m);
  }
  std::ofstream out("steps.csv"), states("states.csv");
  out << "time,original,new,control,observe,transfer,analytic\n" << std::setprecision(16);
  states << "time,x1,x2,u1,u2,z1,z2,v1,v2\n" << std::setprecision(16);
  std::array<double, 5> exact{}, original{}, state{};
  std::vector<double> time;
  std::array<std::vector<double>, 5> outputs;
  for (int i = 0; i <= 2400; ++i)
  {
    double t = i * .005, w = std::sqrt(19.);
    double ref = 1 + std::exp(-t) * (-std::cos(w * t) + 4 / w * std::sin(w * t));
    time.push_back(t);
    out << t;
    states << t;
    for (int j = 0; j < 5; ++j)
    {
      double y = j == 4 ? stepTransfer(t) : results[j][i].output;
      outputs[j].push_back(y);
      out << ',' << y;
      exact[j] = std::max(exact[j], std::abs(y - ref));
      original[j] = std::max(original[j], std::abs(y - results[0][i].output));
      if (j < 4)
      {
        auto x = results[j][i].state;
        states << ',' << x[0] << ',' << x[1];
        state[j] = std::max(state[j], (transforms[j] * x - results[0][i].state).cwiseAbs().maxCoeff());
      }
    }
    out << ',' << ref << '\n';
    states << '\n';
  }
  for (int j = 0; j < 5; ++j)
  {
    std::cout << j << " errors " << exact[j] << " " << original[j] << " " << state[j] << '\n';
    if (!out || !states || std::max({exact[j], original[j], state[j]}) > 1e-9)
    {
      throw std::runtime_error("consistency");
    }
  }
#ifdef PLOTS
  auto fig = matplot::figure(true);
  matplot::plot(time, outputs[0], time, outputs[1], "--", time, outputs[4], ":", time, outputs[2], "-.", time,
                outputs[3], "--");
  matplot::legend({"Original", "New", "Transfer", "Control", "Observe"});
  matplot::xlabel("t, s");
  matplot::ylabel("y");
  fig->save("states.svg");
#endif
}
