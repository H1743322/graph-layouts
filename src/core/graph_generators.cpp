#include "graph_generators.hpp"
#include <cstdint>
#include <limits>
#include <stdexcept>

static Graph makeLattice(int rows, int cols, bool directed, bool wrap) {
    if (rows <= 0 || cols <= 0)
        throw std::invalid_argument("Graph dimensions must be positive.");
    if (rows > std::numeric_limits<int>::max() / cols)
        throw std::length_error("Graph dimensions overflow the integer node count.");

    Graph g(directed);
    const int count = rows * cols;
    std::size_t edges = 2 * static_cast<std::size_t>(count);
    if (!wrap)
        edges -= static_cast<std::size_t>(rows) + cols;
    g.reserve(count, edges);
    for (int i = 0; i < count; ++i)
        g.addNode(i);

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const int node = row * cols + col;
            if (wrap || col + 1 < cols)
                g.addEdge(node, row * cols + (col + 1) % cols);
            if (wrap || row + 1 < rows)
                g.addEdge(node, ((row + 1) % rows) * cols + col);
        }
    }
    return g;
}

Graph makeGrid(int rows, int cols, bool directed) {
    return makeLattice(rows, cols, directed, false);
}

Graph makeTorus(int rows, int cols, bool directed) {
    return makeLattice(rows, cols, directed, true);
}

static void buildSierpinskiRec(Graph& g, int a, int b, int c, int depth, int& nextNodeId) {
    if (depth == 0) {
        g.addEdgeById(a, b);
        g.addEdgeById(b, c);
        g.addEdgeById(c, a);
        return;
    }

    int ab = ++nextNodeId;
    int bc = ++nextNodeId;
    int ca = ++nextNodeId;

    buildSierpinskiRec(g, a, ab, ca, depth - 1, nextNodeId);
    buildSierpinskiRec(g, ab, b, bc, depth - 1, nextNodeId);
    buildSierpinskiRec(g, ca, bc, c, depth - 1, nextNodeId);
}

Graph makeSierpinski(int depth, bool directed) {
    if (depth < 0)
        throw std::invalid_argument("Sierpinski depth cannot be negative.");

    std::int64_t triangles = 1;
    for (int level = 0; level < depth; ++level) {
        triangles *= 3;
        if ((3 * triangles + 3) / 2 > std::numeric_limits<NodeId>::max())
            throw std::length_error("Sierpinski depth overflows the integer node IDs.");
    }

    Graph g(directed);
    g.reserve((3 * triangles + 3) / 2, 3 * triangles);
    int nextNodeId = 2;
    buildSierpinskiRec(g, 0, 1, 2, depth, nextNodeId);
    return g;
}
