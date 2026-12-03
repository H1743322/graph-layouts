#include "render.hpp"
#include <GL/gl.h>
#include <cassert>
#include <cmath>

Render::Render(Graph* g) : graph_(g) {}

void Render::setWindowSize(float w, float h) {
    w_ = w;
    h_ = h;
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
}

void Render::applyCameraTransform(const Camera2D& camera) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0f, w_, 0.0f, h_, -1.0f, 1.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glTranslatef(w_ * 0.5f, h_ * 0.5f, 0.0f);
    glScalef(camera.zoom, camera.zoom, 1.0f);
    glTranslatef(-camera.x, -camera.y, 0.0f);
}

void Render::renderGrid(const Camera2D& camera) {
    const double zoom = camera.zoom;
    const double spacing = std::exp2(std::ceil(std::log2(64.0 / zoom))) * zoom;
    const double originX = w_ * 0.5 - camera.x * zoom;
    const double originY = h_ * 0.5 - camera.y * zoom;

    glPushMatrix();
    glLoadIdentity();
    glLineWidth(1.0f);
    glColor3f(0.17f, 0.18f, 0.19f);
    glBegin(GL_LINES);

    for (double x = std::fmod(originX, spacing); x < w_; x += spacing) {
        glVertex2d(x, 0.0);
        glVertex2d(x, h_);
    }
    for (double y = std::fmod(originY, spacing); y < h_; y += spacing) {
        glVertex2d(0.0, y);
        glVertex2d(w_, y);
    }

    glEnd();
    glPopMatrix();
}

void Render::renderEdges() {
    assert(graph_->nodes.size() == graph_->adj.size());

    glLineWidth(1.5f);
    glColor3f(1.f, 1.f, 1.f);
    glBegin(GL_LINES);

    for (size_t i = 0; i < graph_->nodes.size(); ++i) {
        const auto& src = graph_->nodes[i];
        for (const auto& edge : graph_->edgesFrom(i)) {
            const auto& dst = graph_->nodes[edge.dst];
            glVertex2f(src.x, src.y);
            glVertex2f(dst.x, dst.y);
        }
    }

    glEnd();
}
void Render::renderNodes(float nodeSize, const Camera2D& camera) {
    if (nodeSize < 0.1f)
        return;
    glPointSize(nodeSize * camera.zoom);
    glColor3f(1.f, 0.f, 0.f);

    glBegin(GL_POINTS);
    for (const auto& n : graph_->nodes)
        glVertex2f(n.x, n.y);
    glEnd();
}

void Render::renderGraph(const Camera2D& camera, float nodeSize, bool showOrigin, bool showGrid) {
    if (!std::isfinite(camera.zoom) || camera.zoom <= 0.0f) {
        return;
    }

    glDisable(GL_DEPTH_TEST);
    applyCameraTransform(camera);

    if (showGrid) {
        renderGrid(camera);
    }

    renderEdges();
    renderNodes(nodeSize, camera);

    if (showOrigin) {
        glPointSize(7.0f);
        glColor3f(0.72f, 0.76f, 0.8f);
        glBegin(GL_POINTS);
        glVertex2f(0.0f, 0.0f);
        glEnd();
    }
}
