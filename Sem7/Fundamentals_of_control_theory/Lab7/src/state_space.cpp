#include "state_space.hpp"
#include <array>
#include <boost/numeric/odeint/stepper/runge_kutta_cash_karp54.hpp>
#include <complex>
#include <stdexcept>

Matrix Model::reach() const
{
  Matrix q;
  q << b, a * b;
  return q;
}

Matrix Model::observe() const
{
  Matrix o;
  o << c, c * a;
  return o;
}

Model Model::transform(Matrix m) const
{
  if (!m.fullPivLu().isInvertible())
  {
    throw std::runtime_error("singular basis");
  }
  return {m.inverse() * a * m, m.inverse() * b, c * m};
}

double Model::transferError() const
{
  auto n1 = c.dot(b);
  auto n0 = c.dot((a - a.trace() * Matrix::Identity()) * b);
  return std::max({std::abs(n1 - 5), std::abs(n0 - 20), std::abs(a.trace() + 2), std::abs(a.determinant() - 20)});
}

std::vector<Sample> integrate(const Model & model)
{
  using State = std::array<double, 2>;
  auto rhs = [&](const State & u, State & du, double)
  {
    Eigen::Map<Vector> derivative(du.data());
    derivative = model.a * Eigen::Map<const Vector>(u.data()) + model.b;
  };
  boost::numeric::odeint::runge_kutta_cash_karp54<State> solver;
  State u{};
  std::vector<Sample> data;
  for (int i = 0; i <= 2400; ++i)
  {
    Vector x(u[0], u[1]);
    data.push_back({x, model.c.dot(x)});
    solver.do_step(rhs, u, i * .005, .005);
  }
  return data;
}

double stepTransfer(double t)
{
  std::complex<double> p(-1, std::sqrt(19.));
  auto residue = (5. * p + 20.) / (p * (2. * p + 2.));
  return 1 + 2 * std::real(residue * std::exp(p * t));
}
