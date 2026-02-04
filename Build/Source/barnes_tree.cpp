#include <iostream>

#include "barnes_tree.hpp"

unsigned int body_counter = 0;

Quadrant Body::GetQuadrant(double qsize)
{
    double s = qsize / 2.0;
    Quadrant result = Quadrant::None;

    if (y >= s + offy) {
        if(x <= s + offx) {
            result = Quadrant::NW;
        } else {
            result = Quadrant::NE;
        }
    } else {
        if (x <= s + offx) {
            result = Quadrant::SW;
        } else {
            result = Quadrant::SE;
        }  
    }

    return result;
}

static Node* MakeFromBody(Body body) { return new Node(body); }

Body Body::MeanBody(Body b1, Body b2) 
{
    Body mean = { b1.mass + b2.mass };
    mean.x = (b1.mass * b1.x + b2.mass * b2.x) / mean.mass;
    mean.y = (b1.mass * b1.y + b2.mass * b2.y) / mean.mass;
    return mean;
}

Body::Body(double mass, double x, double y, double vx, double vy, double offx, double offy) : 
mass(mass), x(x), y(y), offx(offx), offy(offy), vx(vx), vy(vy), id(body_counter++) {}

Node::Node(Body body, double size, bool internal) :
size(size), body(body), internal(internal) {}

Node::~Node() 
{
    for(auto node : this->children) if(node) delete node;
}

void Node::AddChild(Node* child)
{
    unsigned int q = (unsigned int)child->body.GetQuadrant(this->size);

    if(!this->children[q])
    {
        this->children[q] = child;
    }
    else 
    {
        if(this->children[q]->internal) 
        {
            child->body.offx += this->size / 2.0 * (q == 1 || q == 3);
            child->body.offy += this->size / 2.0 * (q == 0 || q == 1);

            this->children[q]->AddChild(child);
        }
        else 
        {
            Node* internal_node = new Node({}, this->size / 2.0, true);

            this->children[q]->body.offx += internal_node->size * (q == 1 || q == 3);
            this->children[q]->body.offy += internal_node->size * (q == 0 || q == 1);
            child->body.offx += internal_node->size * (q == 1 || q == 3);
            child->body.offy += internal_node->size * (q == 0 || q == 1);

            internal_node->AddChild(this->children[q]);
            internal_node->AddChild(child);

            this->children[q] = internal_node;
        }
    }

    this->body = Body::MeanBody(this->body, child->body);
    return;
}

void DebugPrint(Node* root)
{
    std::cout << (root->internal ? "{\n(Internal)" : "{\n(External)") << std::endl;
    std::cout << "- mass: " << root->body.mass << (root->internal ? "(CoM)" : "") << std::endl;
    std::cout << "- x: " << root->body.x << (root->internal ? "(CoM)" : "") << std::endl;
    std::cout << "- y: " << root->body.y << (root->internal ? "(CoM)" : "") << std::endl; 
    std::cout << "- size: " << root->size << std::endl;
    std::cout << "- Children [" << std::endl;

    int quad = 0;
    for(auto child : root->children)
        {
            switch (quad)
            {
            case 0:
                std::cout << "- (NW): ";
                break;
            case 1:
                std::cout << "- (NE): ";
                break;
            case 2:
                std::cout << "- (SW): ";
                break;
             case 3:
                std::cout << "- (SE): ";
                break;
            }

            if(child) DebugPrint(child);
            else std::cout << "nullptr" << std::endl;
            quad++;
        }
    std::cout << "]\n}" << std::endl;
}

bool Body::operator==(const Body& other) const {
    return id == other.id;
}

void Body::Integrate(Body& b, double h, const std::pair<double, double>& F) 
{
    if (b.mass == 0.0) return;

    double ax = F.first  / b.mass;
    double ay = F.second / b.mass;

    b.x += b.vx * h + 0.5 * ax * h * h;
    b.y += b.vy * h + 0.5 * ay * h * h;

    b.vx += ax * h;
    b.vy += ay * h;
}

Force Update(Node* root, const Body& sel_body)
{
    if(!root || root->body == sel_body) return {};
    double distance = Body::Distance(sel_body, root->body);

    if(root->internal && root->size / distance >= THETA)
    {
        Force result = {};
        for(auto& child : root->children)
        {
            auto force = Update(child, sel_body);
            result.first += force.first;
            result.second += force.second;
        }
        return result;
    }

    return ComputeForce(sel_body, root->body, distance);
}

double Body::Distance(Body b1, Body b2)
{
    return sqrt(SQR(b1.x - b2.x) + SQR(b1.y - b2.y));
}

std::pair<double, double> ComputeForce(Body b1, Body b2, double r)
{
    std::pair<double, double> vec = {};

    double mod = G * b1.mass * b2.mass / powl(r * r + EPS * EPS, 1.5);

    vec.first = mod * (b2.x - b1.x);
    vec.second = mod * (b2.y - b1.y);

    return vec;
}

/*
std::pair<double, double> ComputeForce(Body b1, Body b2, double r)
{
    std::pair<double, double> vec = {};

    double mod = G * b1.mass * b2.mass / powl(r * r + 0.01 * 0.01, 1.5);

    vec.first = mod * (b2.x - b1.x);
    vec.second = mod * (b2.y - b1.y);

    return vec;
}
*/