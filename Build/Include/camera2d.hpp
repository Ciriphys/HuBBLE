#pragma once

#include <GLFW/glfw3.h>

class Camera2D {
public:
    Camera2D();

    void SetCenter(float x, float y);
    void SetZoom(float z);

    float Cx() const;
    float Cy() const;
    float Zoom() const;

    void OnScroll(double yoff);
    void OnDrag(GLFWwindow* win, int fbw, int fbh, float worldSize);
    void BuildMvp(float* out16, int fbw, int fbh, float worldSize) const;

private:
    float cx;
    float cy;
    float zoom;

    bool dragging;
    double lastX;
    double lastY;
};