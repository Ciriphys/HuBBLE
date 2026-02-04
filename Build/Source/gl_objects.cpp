#include "gl_objects.hpp"
#include <cstdio>
#include <cstdlib>

void die(const std::string& msg) {
    std::fprintf(stderr, "%s\n", msg.c_str());
    std::exit(1);
}

GlShader::GlShader() : id(0) {}

GlShader::GlShader(GLenum type, const char* src) : id(0) {
    id = glCreateShader(type);
    glShaderSource(id, 1, &src, nullptr);
    glCompileShader(id);

    GLint ok = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(id, 2048, nullptr, log);
        die(std::string("Shader compile error:\n") + log);
    }
}

GlShader::GlShader(GlShader&& other) noexcept : id(other.id) {
    other.id = 0;
}

GlShader& GlShader::operator=(GlShader&& other) noexcept {
    if (this == &other) return *this;
    Reset();
    id = other.id;
    other.id = 0;
    return *this;
}

GlShader::~GlShader() {
    Reset();
}

void GlShader::Reset() {
    if (id) glDeleteShader(id);
    id = 0;
}

GLuint GlShader::Id() const {
    return id;
}

GlProgram::GlProgram() : id(0) {}

GlProgram::GlProgram(const char* vs, const char* fs) : id(0) {
    GlShader v(GL_VERTEX_SHADER, vs);
    GlShader f(GL_FRAGMENT_SHADER, fs);

    id = glCreateProgram();
    glAttachShader(id, v.Id());
    glAttachShader(id, f.Id());
    glLinkProgram(id);

    GLint ok = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(id, 2048, nullptr, log);
        die(std::string("Program link error:\n") + log);
    }
}

GlProgram::GlProgram(GlProgram&& other) noexcept : id(other.id) {
    other.id = 0;
}

GlProgram& GlProgram::operator=(GlProgram&& other) noexcept {
    if (this == &other) return *this;
    Reset();
    id = other.id;
    other.id = 0;
    return *this;
}

GlProgram::~GlProgram() {
    Reset();
}

void GlProgram::Reset() {
    if (id) glDeleteProgram(id);
    id = 0;
}

void GlProgram::Use() const {
    glUseProgram(id);
}

GLint GlProgram::Uniform(const char* name) const {
    return glGetUniformLocation(id, name);
}

GLuint GlProgram::Id() const {
    return id;
}

GlMesh2D::GlMesh2D() : vao(0), vbo(0), vertexCount(0) {}

GlMesh2D::GlMesh2D(GlMesh2D&& other) noexcept
    : vao(other.vao), vbo(other.vbo), vertexCount(other.vertexCount) {
    other.vao = 0;
    other.vbo = 0;
    other.vertexCount = 0;
}

GlMesh2D& GlMesh2D::operator=(GlMesh2D&& other) noexcept {
    if (this == &other) return *this;
    Reset();
    vao = other.vao;
    vbo = other.vbo;
    vertexCount = other.vertexCount;
    other.vao = 0;
    other.vbo = 0;
    other.vertexCount = 0;
    return *this;
}

GlMesh2D::~GlMesh2D() {
    Reset();
}

void GlMesh2D::Ensure() {
    if (!vao) glGenVertexArrays(1, &vao);
    if (!vbo) glGenBuffers(1, &vbo);
}

void GlMesh2D::Upload(const std::vector<float>& xy) {
    Ensure();
    vertexCount = (GLsizei)(xy.size() / 2);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(xy.size() * sizeof(float)), xy.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glBindVertexArray(0);
}

void GlMesh2D::Bind() const {
    glBindVertexArray(vao);
}

GLsizei GlMesh2D::VertexCount() const {
    return vertexCount;
}

void GlMesh2D::Reset() {
    if (vbo) glDeleteBuffers(1, &vbo);
    if (vao) glDeleteVertexArrays(1, &vao);
    vao = 0;
    vbo = 0;
    vertexCount = 0;
}