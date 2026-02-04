#pragma once

#include "barnes_tree.hpp"

#include <vector>

#define M_0 1.0 // 1e7
#define A_PARAM 0.25
#define PI 3.14159265358979
#define NBODY 2000

double rho(double radius);
double phi(double radius, double M = M_0);
double psi(double radius, double M = M_0);

double eps(double r, double v, double M = M_0);
double f(double eps);

std::vector<Body> GenerateGalaxy(double x0, double y0, double v0x, double v0y, double mass = M_0, unsigned int N = NBODY);
