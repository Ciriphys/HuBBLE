#pragma once

#include <array>
#include <utility>

#define G 2.0 // 4.986e-6
#define THETA 2.0
#define RMAX 0.5 * SIZE
#define SIZE 45.0
#define EPS 0.25
#define SQR(x) ((x) * (x))

using Force = std::pair<double, double>;
extern unsigned int body_counter;

enum class Quadrant : int 
{
    NW = 0,
    NE = 1, 
    SW = 2, 
    SE = 3,

    None = -1
};

struct Body
{
    double mass;
    double x, y;
    double offx, offy;
    double vx, vy; 

    Body(double mass = 0.0, double x = 0.0, double y = 0.0, double vx = 0.0, double vy = 0.0, double offx = 0.0, double offy = 0.0);
    Quadrant GetQuadrant(double size); 

    static Body MeanBody(Body b1, Body b2);
    static double Distance(Body b1, Body b2);
    static void Integrate(Body& b, double h, const std::pair<double,double>& F);

    bool operator==(const Body& other) const;

    private:
        unsigned int id;
};

struct Node 
{
    std::array<Node*, 4> children = {}; 
    
    Body body;
    double size;
    bool internal;

    Node(Body body = {}, double size = 0.0, bool internal = false);
    void AddChild(Node* child);

    ~Node();
};

Force Update(Node* root, const Body& sel_body);
void DebugPrint(Node* root);
Force ComputeForce(Body b1, Body b2, double r);