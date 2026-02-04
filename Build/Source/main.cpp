#include <vector>
#include <cmath>
#include <algorithm>
#include <random>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "plummer.hpp"
#include "barnes_tree.hpp"

#include "camera2d.hpp"
#include "renderer.hpp"

using Force = std::pair<double,double>;

static const char* VS = R"(#version 330 core
layout(location=0) in vec2 aPos;
uniform mat4 uMVP;
void main(){ gl_Position = uMVP*vec4(aPos,0.0,1.0); }
)";

static const char* FS = R"(#version 330 core
uniform vec3 uColor;
out vec4 FragColor;
void main(){ FragColor=vec4(uColor,1.0); }
)";

static void drawSquare(float x, float y, float s, std::vector<float>& xy) {
    xy.insert(xy.end(), {
        x, y,   x+s, y,
        x+s, y, x+s, y+s,
        x+s, y+s, x, y+s,
        x, y+s, x, y
    });
}

static void collectGridLines(const Node* n, float x, float y, float s, std::vector<float>& xy) {
    drawSquare(x, y, s, xy);
    if (!n || !n->internal) return;

    float hs = s * 0.5f;
    collectGridLines(n->children[(int)Quadrant::NW], x,    y+hs, hs, xy);
    collectGridLines(n->children[(int)Quadrant::NE], x+hs, y+hs, hs, xy);
    collectGridLines(n->children[(int)Quadrant::SW], x,    y,    hs, xy);
    collectGridLines(n->children[(int)Quadrant::SE], x+hs, y,    hs, xy);
}

static void collectPoints(const Node* n, std::vector<float>& xy) {
    if (!n) return;
    if (!n->internal) {
        xy.push_back((float)n->body.x);
        xy.push_back((float)n->body.y);
    }
    for (auto* c : n->children) collectPoints(c, xy);
}

static void collectForces(const std::vector<Body>& bodies, const std::vector<Force>& forces, float scale, std::vector<float>& xy) {
    xy.clear();
    xy.reserve(bodies.size() * 4);

    for (size_t i = 0; i < bodies.size(); ++i) {
        float x = (float)bodies[i].x;
        float y = (float)bodies[i].y;

        float fx = (float)forces[i].first;
        float fy = (float)forces[i].second;

        float len = std::sqrt(fx * fx + fy * fy) + 1e-12f;
        float sx = (fx / len) * scale;
        float sy = (fy / len) * scale;

        xy.push_back(x);      xy.push_back(y);
        xy.push_back(x + sx); xy.push_back(y + sy);
    }
}

int main() {
    const double Mgal = M_0;
    const double Rsep = 0.05 * SIZE;
    const double R = Rsep / 2.0;
    const double Mtot = 2.0 * Mgal;
    const double v_orbit = std::sqrt(G * Mtot / (4.0 * R));

    double xx = SIZE / 2.0;
    double yy = SIZE / 2.0;

    std::vector<Body> gal1 = GenerateGalaxy(xx - R, yy, 0.0, +v_orbit, Mgal, 3000);
    std::vector<Body> gal2 = GenerateGalaxy(xx + R, yy, 0.0, -v_orbit, Mgal, 3000);

    std::vector<Body> bodies;
    bodies.reserve(gal1.size() + gal2.size());
    bodies.insert(bodies.end(), gal1.begin(), gal1.end());
    bodies.insert(bodies.end(), gal2.begin(), gal2.end());

    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* win = glfwCreateWindow(1200, 800, "HuBBLE: Hut-Barnes N-Body Lagrangian Engine", nullptr, nullptr);
    if (!win) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(win);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        glfwTerminate();
        return -1;
    }
    glfwSwapInterval(1);

    glPointSize(6.0f);
    glLineWidth(2.0f);

    Renderer renderer(VS, FS);

    Camera2D camera;
    camera.SetCenter(SIZE * 0.5f, SIZE * 0.5f);
    camera.SetZoom(8.0f);

    glfwSetWindowUserPointer(win, &camera);
    glfwSetScrollCallback(win, [](GLFWwindow* w, double, double yoff) {
        auto* cam = (Camera2D*)glfwGetWindowUserPointer(w);
        cam->OnScroll(yoff);
    });

    bool showGrid = false;
    bool showForces = false;
    bool keyDPressed = false;

    std::vector<float> gridXY;
    std::vector<float> ptsXY;
    std::vector<float> forceXY;

    Node* tree = nullptr;

    const double h = 0.01 * std::sqrt(A_PARAM*A_PARAM*A_PARAM / (G * M_0));

    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();

        bool isD = glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS;
        bool isShift = glfwGetKey(win, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(win, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
        bool isQ = glfwGetKey(win, GLFW_KEY_Q) == GLFW_PRESS || glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS;

        if (isQ) glfwSetWindowShouldClose(win, true);

        if (isD && !keyDPressed) {
            if (isShift) showForces = !showForces;
            else showGrid = !showGrid;
            keyDPressed = true;
        }
        if (!isD) keyDPressed = false;

        bodies.erase(
            std::remove_if(
                bodies.begin(), bodies.end(),
                [&](const Body& b) { return (b.x < 0.0 || b.y < 0.0 || b.x > SIZE || b.y > SIZE); }
            ),
            bodies.end()
        );

        if (tree) delete tree;
        tree = new Node({}, SIZE, true);
        for (const auto& b : bodies) tree->AddChild(new Node(b));

        std::vector<Force> Ft;
        Ft.reserve(bodies.size());
        for (const auto& body : bodies) Ft.push_back(Update(tree, body));

        for (size_t i = 0; i < bodies.size(); ++i) {
            if (bodies[i].mass == 0.0) continue;
            double invm = 1.0 / bodies[i].mass;
            bodies[i].vx += 0.5 * h * Ft[i].first * invm;
            bodies[i].vy += 0.5 * h * Ft[i].second * invm;
            bodies[i].x += h * bodies[i].vx;
            bodies[i].y += h * bodies[i].vy;
        }

        delete tree;
        tree = new Node({}, SIZE, true);
        for (const auto& b : bodies) tree->AddChild(new Node(b));

        std::vector<Force> Fnext;
        Fnext.reserve(bodies.size());
        for (const auto& body : bodies) Fnext.push_back(Update(tree, body));

        for (size_t i = 0; i < bodies.size(); ++i) {
            if (bodies[i].mass == 0.0) continue;
            double invm = 1.0 / bodies[i].mass;
            bodies[i].vx += 0.5 * h * Fnext[i].first * invm;
            bodies[i].vy += 0.5 * h * Fnext[i].second * invm;
        }

        ptsXY.clear();
        collectPoints(tree, ptsXY);
        renderer.Points().Upload(ptsXY);

        if (showGrid) {
            gridXY.clear();
            collectGridLines(tree, 0.0f, 0.0f, (float)SIZE, gridXY);
            renderer.Grid().Upload(gridXY);
        }

        if (showForces) {
            collectForces(bodies, Fnext, 0.1f, forceXY);
            renderer.Forces().Upload(forceXY);
        }

        int fbw = 0, fbh = 0;
        glfwGetFramebufferSize(win, &fbw, &fbh);

        camera.OnDrag(win, fbw, fbh, (float)SIZE);

        float mvp[16];
        camera.BuildMvp(mvp, fbw, fbh, (float)SIZE);

        renderer.BeginFrame(fbw, fbh);
        renderer.SetMvp(mvp);

        if (showGrid) {
            renderer.SetColor(0.35f, 0.65f, 1.0f);
            renderer.DrawLines(renderer.Grid());
        }

        renderer.SetColor(1.0f, 0.85f, 0.25f);
        renderer.DrawPoints(renderer.Points());

        if (showForces) {
            renderer.SetColor(1.0f, 0.2f, 0.2f);
            renderer.DrawLines(renderer.Forces());
        }

        renderer.EndFrame();
        glfwSwapBuffers(win);
    }

    if (tree) delete tree;
    glfwTerminate();
    return 0;
}