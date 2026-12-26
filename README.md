# Graph Layouts

Implementation of graph layout algorithms and a minimal GUI used to visualize layouts and experiment with algorithm parameters.

## Layout Algorithms

- [x] Fruchterman–Reingold
    - [ ] Grid Optimization
- [x] Kamada–Kawai
- [x] Eades
- [x] Harel-Koren
- [ ] Walshaw
- [ ] High-Dimensional Embedding (HDE)
- [ ] Yifan Hu

## Build & Run

```bash
make buildAll
make
```

## Examples

### 30 × 40 torus · Harel–Koren

![30 × 40 torus](docs/torus30x40_hk.png)

### Sierpiński triangle at depth 5 · Kamada–Kawai

![Sierpiński triangle](docs/sierpinski5_kk.png)

### 3elt · Harel–Koren

![3elt](docs/3elt_hk.png)

### 4elt · Harel–Koren

![4elt](docs/4elt_hk.png)

## References
- D. Harel, Y. Koren.
  *A Fast Multi-Scale Method for Drawing Large Graphs*.

- T. Kamada, S. Kawai.
  *An Algorithm for Drawing General Undirected Graphs*.

- T. M. J. Fruchterman, E. M. Reingold.
  *Graph Drawing by Force-Directed Placement*.

- C. Walshaw.
  *A Multilevel Algorithm for Force-Directed Graph Drawing*.
