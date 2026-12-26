#include "render.hpp"
#include "camera.hpp"
#include "graph.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <glad/glad.h>
#include <limits>
#include <print>
#include <vector>

namespace {

using Position = std::array<float, 2>;
constexpr float minGridSpacing = 64.0f;

constexpr char vertexShader[] = R"(#version 330 core
layout(location = 0) in vec2 position;
uniform mat2 transform;
uniform vec2 center;
uniform int gridRadius;
uniform float gridSpacing;

void main() {
    vec2 p = position;
    if (gridRadius > 0) {
        float offset = float(gl_InstanceID - gridRadius);
        float extent = (gl_VertexID % 2 == 0) ? -gridRadius : gridRadius;
        p = gl_VertexID < 2 ? vec2(offset, extent) : vec2(extent, offset);
        p *= gridSpacing;
    }
    gl_Position = vec4(transform * (p - center), 0.0, 1.0);
}
)";

constexpr char fragmentShader[] = R"(#version 330 core
uniform vec3 color;
out vec4 fragColor;

void main() {
    fragColor = vec4(color, 1.0);
}
)";

bool attachShader(GLuint program, GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    if (!shader) {
        std::println(stderr, "[render] Could not create a shader.");
        return false;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled) {
        glAttachShader(program, shader);
    } else {
        char log[1024]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        const char* stage = type == GL_VERTEX_SHADER ? "Vertex" : "Fragment";
        std::println(stderr, "[render] {} shader: {}", stage, log);
    }
    glDeleteShader(shader);
    return compiled;
}

GLuint createProgram() {
    const GLuint program = glCreateProgram();
    if (!program) {
        std::println(stderr, "[render] Could not create the graph shader program.");
        return 0;
    }
    if (!attachShader(program, GL_VERTEX_SHADER, vertexShader) ||
        !attachShader(program, GL_FRAGMENT_SHADER, fragmentShader)) {
        glDeleteProgram(program);
        return 0;
    }

    glLinkProgram(program);
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[1024]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);
        std::println(stderr, "[render] Could not link graph shaders: {}", log);
        return 0;
    }
    return program;
}

bool reportGlErrors(const char* stage) {
    bool failed = false;
    while (const GLenum error = glGetError()) {
        std::println(stderr, "[render] OpenGL error {:#06x} {}", error, stage);
        failed = true;
    }
    return failed;
}

template <typename Element>
std::expected<GLuint, const char*> uploadBuffer(const std::vector<Element>& data, GLenum usage) {
    if (data.size() >
        static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(Element)) {
        return std::unexpected("Graph buffer exceeds the OpenGL size limit.");
    }

    GLuint buffer = 0;
    glGenBuffers(1, &buffer);
    if (!buffer) {
        reportGlErrors("creating a graph buffer");
        return std::unexpected("Could not create a graph buffer.");
    }

    // Upload without changing the vertex array's active index buffer.
    glBindBuffer(GL_COPY_WRITE_BUFFER, buffer);
    glBufferData(GL_COPY_WRITE_BUFFER, static_cast<GLsizeiptr>(data.size() * sizeof(Element)),
                 data.data(), usage);
    glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
    if (reportGlErrors("uploading graph geometry")) {
        glDeleteBuffers(1, &buffer);
        return std::unexpected("OpenGL could not upload graph geometry.");
    }

    return buffer;
}

std::vector<Position> packPositions(const Graph& graph) {
    std::vector<Position> positions;
    positions.reserve(graph.nodeCount());
    for (const auto& node : graph.nodes()) {
        positions.push_back({node.pos.x, node.pos.y});
    }
    return positions;
}

std::expected<GLuint, const char*> createVertexArray(GLuint positions, GLuint indices) {
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    if (!vao) {
        reportGlErrors("creating a vertex array");
        return std::unexpected("Could not create a vertex array.");
    }

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, positions);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Position), nullptr);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    if (reportGlErrors("configuring a vertex array")) {
        glDeleteVertexArrays(1, &vao);
        return std::unexpected("Could not configure a vertex array.");
    }
    return vao;
}

} // namespace

Render::Render() {
    reportGlErrors("before renderer initialization");
    program_ = createProgram();
    if (!program_)
        return;
    transformLocation_ = glGetUniformLocation(program_, "transform");
    centerLocation_ = glGetUniformLocation(program_, "center");
    gridRadiusLocation_ = glGetUniformLocation(program_, "gridRadius");
    gridSpacingLocation_ = glGetUniformLocation(program_, "gridSpacing");
    colorLocation_ = glGetUniformLocation(program_, "color");
}

Render::~Render() {
    deleteGeometry(vao_, positions_, indices_);
    glDeleteVertexArrays(1, &emptyVao_);
    glDeleteProgram(program_);
}

void Render::deleteGeometry(GLuint vao, GLuint positions, GLuint indices) {
    glDeleteVertexArrays(1, &vao);
    const GLuint buffers[] = {positions, indices};
    glDeleteBuffers(2, buffers);
}

std::expected<void, const char*> Render::uploadGraph(const Graph& graph) {
    constexpr auto maxDrawCount = static_cast<std::size_t>(std::numeric_limits<GLsizei>::max());
    const auto edgeCount = graph.edgeCount();
    if (graph.nodeCount() > maxDrawCount || edgeCount > maxDrawCount / 2) {
        return std::unexpected("Graph exceeds the OpenGL draw count limit.");
    }

    std::vector<GLuint> indices;
    indices.reserve(2 * edgeCount);
    for (const auto& edge : graph.edges()) {
        indices.push_back(edge.from);
        indices.push_back(edge.to);
    }

    reportGlErrors("before graph upload");
    const auto positions = uploadBuffer(packPositions(graph), GL_DYNAMIC_DRAW);
    if (!positions) {
        return std::unexpected(positions.error());
    }

    const auto indexBuffer = uploadBuffer(indices, GL_STATIC_DRAW);
    if (!indexBuffer) {
        glDeleteBuffers(1, &*positions);
        return std::unexpected(indexBuffer.error());
    }

    const auto vao = createVertexArray(*positions, *indexBuffer);
    if (!vao) {
        deleteGeometry(0, *positions, *indexBuffer);
        return std::unexpected(vao.error());
    }

    deleteGeometry(vao_, positions_, indices_);
    vao_ = *vao;
    positions_ = *positions;
    indices_ = *indexBuffer;
    nodeCount_ = static_cast<GLsizei>(graph.nodeCount());
    indexCount_ = static_cast<GLsizei>(indices.size());
    return {};
}

std::expected<void, const char*> Render::uploadPositions(const Graph& graph) {
    if (graph.nodeCount() != static_cast<std::size_t>(nodeCount_)) {
        return std::unexpected("Node count changed. Upload the full graph first.");
    }

    if (nodeCount_ == 0) {
        return {};
    }

    const auto positions = packPositions(graph);
    const auto size = static_cast<GLsizeiptr>(positions.size() * sizeof(Position));
    reportGlErrors("before position upload");
    glBindBuffer(GL_COPY_WRITE_BUFFER, positions_);
    glBufferSubData(GL_COPY_WRITE_BUFFER, 0, size, positions.data());
    glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
    if (reportGlErrors("updating node positions")) {
        return std::unexpected("OpenGL could not update node positions.");
    }
    return {};
}

void Render::setViewport(int windowWidth, int windowHeight, int framebufferWidth,
                         int framebufferHeight) {
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    viewportWidth_ = static_cast<float>(windowWidth);
    viewportHeight_ = static_cast<float>(windowHeight);
}

void Render::renderGraph(const Camera2D& camera, const RenderOptions& options) {
    if (!ready() || viewportWidth_ <= 0 || viewportHeight_ <= 0)
        return;

    glDisable(GL_DEPTH_TEST);
    glUseProgram(program_);

    const float zoom = camera.zoom();
    const float x = 2.0f * zoom / viewportWidth_;
    const float y = 2.0f * zoom / viewportHeight_;
    const float c = std::cos(camera.rotation());
    const float s = std::sin(camera.rotation());
    const float transform[] = {x * c, y * s, -x * s, y * c};
    glUniformMatrix2fv(transformLocation_, 1, GL_FALSE, transform);

    if ((options.showGrid || options.showOrigin) && !emptyVao_) {
        glGenVertexArrays(1, &emptyVao_);
        if (!emptyVao_)
            reportGlErrors("creating the grid and origin vertex array");
    }

    if (options.showGrid && emptyVao_) {
        const float spacing = std::exp2(std::ceil(std::log2(minGridSpacing / zoom)));
        const float halfDiagonal = 0.5f * std::hypot(viewportWidth_, viewportHeight_);
        const int radius = static_cast<int>(std::ceil(halfDiagonal / minGridSpacing)) + 1;
        glBindVertexArray(emptyVao_);
        glUniform1i(gridRadiusLocation_, radius);
        glUniform1f(gridSpacingLocation_, spacing);
        glUniform2f(centerLocation_, std::fmod(camera.x, spacing), std::fmod(camera.y, spacing));
        glUniform3f(colorLocation_, 0.17f, 0.18f, 0.19f);
        glLineWidth(1.0f);
        glDrawArraysInstanced(GL_LINES, 0, 4, 2 * radius + 1);
        glUniform1i(gridRadiusLocation_, 0);
    }

    glUniform2f(centerLocation_, camera.x, camera.y);
    glBindVertexArray(vao_);
    if (indexCount_ > 0) {
        glLineWidth(1.5f);
        glUniform3f(colorLocation_, 1.0f, 1.0f, 1.0f);
        glDrawElements(GL_LINES, indexCount_, GL_UNSIGNED_INT, nullptr);
    }
    if (nodeCount_ > 0 && options.nodeSize >= 0.1f) {
        glPointSize(options.nodeSize * zoom);
        glUniform3f(colorLocation_, 1.0f, 0.0f, 0.0f);
        glDrawArrays(GL_POINTS, 0, nodeCount_);
    }

    if (options.showOrigin && emptyVao_) {
        glBindVertexArray(emptyVao_);
        glVertexAttrib2f(0, 0.0f, 0.0f);
        glPointSize(7.0f);
        glUniform3f(colorLocation_, 0.72f, 0.76f, 0.8f);
        glDrawArrays(GL_POINTS, 0, 1);
    }
    glBindVertexArray(0);
    glUseProgram(0);
}
