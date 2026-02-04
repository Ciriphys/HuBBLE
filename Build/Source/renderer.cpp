#include "renderer.hpp"
#include <GL/glew.h>

Renderer::Renderer(const char* vs, const char* fs)
    : program(vs, fs), uMvp(-1), uColor(-1) {
    uMvp = program.Uniform("uMVP");
    uColor = program.Uniform("uColor");
}

void Renderer::BeginFrame(int fbw, int fbh) {
    glViewport(0, 0, fbw, fbh);
    glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::SetMvp(const float* mvp16) {
    program.Use();
    glUniformMatrix4fv(uMvp, 1, GL_FALSE, mvp16);
}

void Renderer::SetColor(float r, float g, float b) {
    glUniform3f(uColor, r, g, b);
}

void Renderer::DrawLines(const GlMesh2D& mesh) {
    if (mesh.VertexCount() <= 0) return;
    mesh.Bind();
    glDrawArrays(GL_LINES, 0, mesh.VertexCount());
}

void Renderer::DrawPoints(const GlMesh2D& mesh) {
    if (mesh.VertexCount() <= 0) return;
    mesh.Bind();
    glDrawArrays(GL_POINTS, 0, mesh.VertexCount());
}

void Renderer::EndFrame() {
    glBindVertexArray(0);
}

GlMesh2D& Renderer::Grid() { return grid; }
GlMesh2D& Renderer::Points() { return points; }
GlMesh2D& Renderer::Forces() { return forces; }