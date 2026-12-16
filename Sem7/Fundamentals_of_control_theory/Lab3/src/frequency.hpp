#pragma once
#include <array>
#include <complex>
#include <string>

using Complex = std::complex<double>;
using Parameters = std::array<double, 4>;
struct Polynomial
{
    double c0 = 0, c1 = 0, c2 = 0;
    Complex operator()(Complex s) const;
};
struct Link
{
    Polynomial n, d;
    std::string crossings() const;
};
Link model(int i, Parameters p);
Complex explicitValue(int i, Parameters p, double w);
