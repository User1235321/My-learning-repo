#pragma once
#include <eigen3/Eigen/Dense>
#include <string>
#include <vector>

using Matrix = Eigen::Matrix2d;
using Vector = Eigen::Vector2d;
struct Model
{
    Matrix a;
    Vector b;
    Eigen::RowVector2d c;
    Matrix reach() const;
    Matrix observe() const;
    Model transform(Matrix m) const;
    double transferError() const;
};
struct Sample
{
    Vector state;
    double output;
};
std::vector<Sample> integrate(const Model & model);
double stepTransfer(double t);
