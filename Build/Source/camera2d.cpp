#include "camera2d.hpp"
#include <algorithm>

Camera2D::Camera2D()
    : cx(0.0f), cy(0.0f), zoom(1.5f), dragging(false), lastX(0.0), lastY(0.0) {}

void Camera2D::SetCenter(float x, float y) {
    cx = x;
    cy = y;
}

void Camera2D::SetZoom(float z) {
    zoom = std::clamp(z, 0.2f, 100.0f);
}

float Camera2D::Cx() const { return cx; }
float Camera2D::Cy() const { return cy; }
float Camera2D::Zoom() const { return zoom; }

void Camera2D::OnScroll(double yoff) {
    if (yoff > 0.0) zoom *= 1.1f;
    else zoom /= 1.1f;
    zoom = std::clamp(zoom, 0.2f, 100.0f);
}

void Camera2D::OnDrag(GLFWwindow* win, int fbw, int fbh, float worldSize) {
    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(win, &mx, &my);

    int st = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT);
    if (st == GLFW_PRESS) {
        if (!dragging) {
            dragging = true;
            lastX = mx;
            lastY = my;
            return;
        }

        float dx = (float)(mx - lastX);
        float dy = (float)(my - lastY);

        float aspect = (fbh > 0) ? (fbw / (float)fbh) : 1.0f;
        float halfY = worldSize * 0.5f / zoom;
        float halfX = halfY * aspect;

        cx -= dx / (float)fbw * (2.0f * halfX);
        cy += dy / (float)fbh * (2.0f * halfY);

        lastX = mx;
        lastY = my;
    } else {
        dragging = false;
    }
}

void Camera2D::BuildMvp(float* out16, int fbw, int fbh, float worldSize) const {
    float aspect = (fbh > 0) ? (fbw / (float)fbh) : 1.0f;
    float halfY = worldSize * 0.5f / zoom;
    float halfX = halfY * aspect;

    float l = cx - halfX;
    float r = cx + halfX;
    float b = cy - halfY;
    float t = cy + halfY;

    out16[0]  = 2.0f / (r - l); out16[1]  = 0;              out16[2]  = 0;  out16[3]  = 0;
    out16[4]  = 0;              out16[5]  = 2.0f / (t - b); out16[6]  = 0;  out16[7]  = 0;
    out16[8]  = 0;              out16[9]  = 0;              out16[10] = -1; out16[11] = 0;
    out16[12] = -(r + l) / (r - l);
    out16[13] = -(t + b) / (t - b);
    out16[14] = 0;
    out16[15] = 1;
}