#include "plummer.hpp"

#include <random>
#include <ctime>
#include <cmath>

std::mt19937_64 rng(std::time(NULL));

double rho(double radius)
{
    return 0.75 * M_0 / (PI * powl(A_PARAM, 3.0)) * powl(1 + SQR(radius / A_PARAM), -2.5);
}

double phi(double radius, double M)
{
    return -G * M / sqrt(SQR(radius) + SQR(A_PARAM));
}

double psi(double radius, double M)
{
    return -phi(radius, M);
}

double eps(double r, double v, double M)
{
    return 0.5 * v * v - psi(r, M);
}

double f(double eps)
{
    return 24.0 * sqrt(2) / (7.0 * powl(PI, 3)) * (SQR(A_PARAM) / powl(G, 5.0) * powl(M_0, 4.0)) * powl(-eps, 3.5); 
}

std::vector<Body> GenerateGalaxy(double x0, double y0, double v0x, double v0y, double mass, unsigned int N)
{
    std::vector<Body> bodies;
    bodies.reserve(N);

    std::uniform_real_distribution<double> U01(0.0, 1.0);
    std::uniform_real_distribution<double> Uang(0.0, 2.0 * M_PI);

    for(int i = 0; i < N; i++)
    {
        double u = U01(rng);
        double r = A_PARAM * std::pow(u, 1.0/3.0) / std::sqrt(1.0 - std::pow(u, 2.0/3.0));

        double theta_r = Uang(rng);
        double theta_v = Uang(rng);

        double v_esc = std::sqrt(2 * psi(r, mass));
        double q = 0.0;

        while (true) {
            double x1 = U01(rng);
            double x2 = U01(rng);
            q = std::cbrt(x1);
            if (x2 < std::pow(1 - q*q, 3.5)) break;
        }
        double v = q * v_esc;

        double x = x0 + r * std::cos(theta_r);
        double y = y0 + r * std::sin(theta_r);

        double vx = v0x + v * std::cos(theta_v);
        double vy = v0y + v * std::sin(theta_v);

        bodies.emplace_back(mass / N, x, y, vx, vy);
    }

    return bodies;
}