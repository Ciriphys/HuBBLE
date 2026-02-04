#pragma once

#include "gl_objects.hpp"

class Renderer {
public:
    Renderer(const char* vs, const char* fs);

    void BeginFrame(int fbw, int fbh);
    void SetMvp(const float* mvp16);
    void SetColor(float r, float g, float b);
    void DrawLines(const GlMesh2D& mesh);
    void DrawPoints(const GlMesh2D& mesh);
    void EndFrame();

    GlMesh2D& Grid();
    GlMesh2D& Points();
    GlMesh2D& Forces();

private:
    GlProgram program;
    GLint uMvp;
    GLint uColor;

    GlMesh2D grid;
    GlMesh2D points;
    GlMesh2D forces;
};