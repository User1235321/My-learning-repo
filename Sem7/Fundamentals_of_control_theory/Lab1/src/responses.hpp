#pragma once
#include <array>
#include <string>
#include <vector>

struct Link
{
    int id;
    double k = 1.1, t = 0.2, a = 0.3, b = 0.5;
};
struct Response
{
    double h, w;
    std::array<double, 3> singular{};
};
Response analytical(Link link, double time);
std::vector<Response> simulate(Link link, int count);
