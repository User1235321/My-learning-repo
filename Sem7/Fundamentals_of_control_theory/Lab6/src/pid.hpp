#pragma once
#include <complex>
#include <vector>

using C = std::complex<double>;
using Polynomial = std::vector<double>;
struct Loop
{
    Polynomial n, d;
    Polynomial closed() const;
    C value(double w) const;
};
struct Mode
{
    C pole, residue;
};
struct Step
{
    double final;
    std::vector<Mode> modes;
    explicit Step(const Loop & loop);
    double value(double t, bool derivative = false) const;
    double tail(double t) const;
};
Loop automatic();
Loop classical();
