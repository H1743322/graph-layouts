#include "render.hpp"
#include "camera.hpp"
#include "graph.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <glad/glad.h>
#include <limits>
#include <numbers>
#include <vector>

namespace {

using Position = std::array<float, 2>;

template <typename Element>
std::expected<GLuint, const char*> uploadBuffer(const std::vector<Element>& data, GLenum usage) {
    if (data.size() >
        static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(Element)) {
        return std::unexpected("Graph buffer exceeds the OpenGL size limit.");
    }

    // Errors from earlier draws should not be attributed to this upload.
    while (glGetError() != GL_NO_ERROR) {
    }

    GLuint buffer = 0;
    glGenBuffers(1, &buffer);
    if (!buffer) {
        return std::unexpected("Could not create a graph buffer.");
    }

    // Upload without changing the vertex array's active index buffer.
    glBindBuffer(GL_COPY_WRITE_BUFFER, buffer);
    glBufferData(GL_COPY_WRITE_BUFFER, static_cast<GLsizeiptr>(data.size() * sizeof(Element)),
                 data.data(), usage);
    glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
    if (glGetError() != GL_NO_ERROR) {
        glDeleteBuffers(1, &buffer);
        return std::unexpected("OpenGL could not upload graph geometry.");
    }

    return buffer;
}

std::expected<GLuint, const char*> uploadNodeBuffer(const Graph& graph) {
    std::vector<Position> positions;
    positions.reserve(graph.nodes.size());
    for (const auto& node : graph.nodes) {
        positions.push_back({node.pos.x, node.pos.y});
    }
    return uploadBuffer(positions, GL_DYNAMIC_DRAW);
}

std::expected<GLuint, const char*> createGraphVertexArray(GLuint positions, GLuint indices) {
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    if (!vao) {
        return std::unexpected("Could not create the graph vertex array.");
    }

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, positions);
    glVertexPointer(2, GL_FLOAT, sizeof(Position), nullptr);
    glEnableClientState(GL_VERTEX_ARRAY);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    if (glGetError() != GL_NO_ERROR) {
        glDeleteVertexArrays(1, &vao);
        return std::unexpected("Could not configure the graph vertex array.");
    }
    return vao;
}

} // namespace

Render::~Render() { deleteGeometry(vao_, positions_, indices_); }

void Render::deleteGeometry(GLuint vao, GLuint positions, GLuint indices) {
    glDeleteVertexArrays(1, &vao);
    const GLuint buffers[] = {positions, indices};
    glDeleteBuffers(2, buffers);
}

std::expected<void, const char*> Render::uploadGraph(const Graph& graph) {
    assert(graph.nodes.size() == graph.adj.size());

    constexpr auto maxDrawCount = static_cast<std::size_t>(std::numeric_limits<GLsizei>::max());
    const auto edgeCount = graph.getEdgeCount();
    if (graph.nodes.size() > maxDrawCount || edgeCount > maxDrawCount / 2) {
        return std::unexpected("Graph exceeds the OpenGL draw count limit.");
    }

    std::vector<GLuint> indices;
    indices.reserve(2 * edgeCount);
    for (NodeIdx src = 0; src < graph.nodes.size(); ++src) {
        for (const auto& edge : graph.edgesFrom(src)) {
            indices.push_back(static_cast<GLuint>(src));
            indices.push_back(static_cast<GLuint>(edge.dst));
        }
    }

    const auto positions = uploadNodeBuffer(graph);
    if (!positions) {
        return std::unexpected(positions.error());
    }

    const auto indexBuffer = uploadBuffer(indices, GL_STATIC_DRAW);
    if (!indexBuffer) {
        glDeleteBuffers(1, &*positions);
        return std::unexpected(indexBuffer.error());
    }

    const auto vao = createGraphVertexArray(*positions, *indexBuffer);
    if (!vao) {
        deleteGeometry(0, *positions, *indexBuffer);
        return std::unexpected(vao.error());
    }

    deleteGeometry(vao_, positions_, indices_);
    vao_ = *vao;
    positions_ = *positions;
    indices_ = *indexBuffer;
    nodeCount_ = static_cast<GLsizei>(graph.nodes.size());
    indexCount_ = static_cast<GLsizei>(indices.size());
    return {};
}

std::expected<void, const char*> Render::uploadPositions(const Graph& graph) {
    if (graph.nodes.size() != static_cast<std::size_t>(nodeCount_)) {
        return std::unexpected("Node count changed. Upload the full graph first.");
    }

    if (nodeCount_ == 0) {
        return {};
    }

    const auto positions = uploadNodeBuffer(graph);
    if (!positions) {
        return std::unexpected(positions.error());
    }

    const auto vao = createGraphVertexArray(*positions, indices_);
    if (!vao) {
        glDeleteBuffers(1, &*positions);
        return std::unexpected(vao.error());
    }

    deleteGeometry(vao_, positions_);
    vao_ = *vao;
    positions_ = *positions;
    return {};
}

void Render::setViewport(int windowWidth, int windowHeight, int framebufferWidth,
                         int framebufferHeight) {
    viewportWidth_ = static_cast<float>(windowWidth);
    viewportHeight_ = static_cast<float>(windowHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
}

void Render::renderGrid(const Camera2D& camera) {
    const double zoom = camera.zoom();
    const double spacing = std::exp2(std::ceil(std::log2(64.0 / zoom)));
    // The viewport diagonal covers every orientation of the grid.
    const double radius = 0.5 * std::hypot(viewportWidth_, viewportHeight_) / zoom;
    const double gridX = std::fmod(-camera.x, spacing);
    const double gridY = std::fmod(-camera.y, spacing);

    glLineWidth(1.0f);
    glColor3f(0.17f, 0.18f, 0.19f);
    glBegin(GL_LINES);

    for (double x = gridX + std::ceil((-radius - gridX) / spacing) * spacing; x <= radius;
         x += spacing) {
        glVertex2d(x, -radius);
        glVertex2d(x, radius);
    }
    for (double y = gridY + std::ceil((-radius - gridY) / spacing) * spacing; y <= radius;
         y += spacing) {
        glVertex2d(-radius, y);
        glVertex2d(radius, y);
    }

    glEnd();
}

void Render::renderGraph(const Camera2D& camera, const RenderOptions& options) {
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, viewportWidth_, 0.0, viewportHeight_, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const float zoom = camera.zoom();
    glTranslatef(viewportWidth_ * 0.5f, viewportHeight_ * 0.5f, 0.0f);
    glScalef(zoom, zoom, 1.0f);
    glRotatef(camera.rotation() * (180.0f / std::numbers::pi_v<float>), 0.0f, 0.0f, 1.0f);
    if (options.showGrid) {
        renderGrid(camera);
    }
    glTranslatef(-camera.x, -camera.y, 0.0f);

    const bool showNodes = nodeCount_ > 0 && options.nodeSize >= 0.1f;
    if (indexCount_ > 0 || showNodes) {
        glBindVertexArray(vao_);

        if (indexCount_ > 0) {
            glLineWidth(1.5f);
            glColor3f(1.0f, 1.0f, 1.0f);
            glDrawElements(GL_LINES, indexCount_, GL_UNSIGNED_INT, nullptr);
        }
        if (showNodes) {
            glPointSize(options.nodeSize * zoom);
            glColor3f(1.0f, 0.0f, 0.0f);
            glDrawArrays(GL_POINTS, 0, nodeCount_);
        }

        glBindVertexArray(0);
    }

    if (options.showOrigin) {
        glPointSize(7.0f);
        glColor3f(0.72f, 0.76f, 0.8f);
        glBegin(GL_POINTS);
        glVertex2f(0.0f, 0.0f);
        glEnd();
    }
}
