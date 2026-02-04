#pragma once

#include <vector>
#include <string>
#include <GL/glew.h>

void die(const std::string& msg);

class GlShader {
public:
    GlShader();
    GlShader(GLenum type, const char* src);
    GlShader(const GlShader&) = delete;
    GlShader& operator=(const GlShader&) = delete;
    GlShader(GlShader&& other) noexcept;
    GlShader& operator=(GlShader&& other) noexcept;
    ~GlShader();

    void Reset();
    GLuint Id() const;

private:
    GLuint id;
};

class GlProgram {
public:
    GlProgram();
    GlProgram(const char* vs, const char* fs);
    GlProgram(const GlProgram&) = delete;
    GlProgram& operator=(const GlProgram&) = delete;
    GlProgram(GlProgram&& other) noexcept;
    GlProgram& operator=(GlProgram&& other) noexcept;
    ~GlProgram();

    void Reset();
    void Use() const;
    GLint Uniform(const char* name) const;
    GLuint Id() const;

private:
    GLuint id;
};

class GlMesh2D {
public:
    GlMesh2D();
    GlMesh2D(const GlMesh2D&) = delete;
    GlMesh2D& operator=(const GlMesh2D&) = delete;
    GlMesh2D(GlMesh2D&& other) noexcept;
    GlMesh2D& operator=(GlMesh2D&& other) noexcept;
    ~GlMesh2D();

    void Reset();
    void Upload(const std::vector<float>& xy);
    void Bind() const;
    GLsizei VertexCount() const;

private:
    void Ensure();

    GLuint vao;
    GLuint vbo;
    GLsizei vertexCount;
};