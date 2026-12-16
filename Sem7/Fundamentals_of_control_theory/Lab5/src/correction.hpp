#pragma once
struct Design
{
    double z, wn, b, c, n, p1, p2;
};
Design synthesize();
void frequency(Design d);
void step(Design d);
