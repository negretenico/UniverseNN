# UniverseNN

A deterministic, high-performance N-body gravitational simulator built from scratch in C++.

This project is not about graphics.  
It is about numerical stability, deterministic parallelism, and performance under hardware constraints.

---

# Vision

UniverseNN aims to simulate gravitational N-body systems with:

- Deterministic replay
- Numerical stability over long time horizons
- High performance through SIMD and multithreading
- Measured tradeoffs between accuracy and speed

The goal is to explore the intersection of:
- Scientific computing
- Systems engineering
- Floating-point behavior
- Mechanical sympathy

---

# High-Level Architecture

Core components:

1. State Representation (Structure of Arrays)
2. Force Computation Engine
3. Integrator (Leapfrog / Velocity Verlet)
4. Deterministic Scheduler
5. Profiling & Benchmark Harness
6. Barnes–Hut Approximation Engine (Phase 5+)

---

# Rollout Plan

---

## Phase 0 — Design & Mathematical Foundations

### Goals
- Define physical model
- Select integrator
- Specify determinism guarantees

### Deliverables
- Design document (5–8 pages)
- Equations of motion
- Integrator comparison (Euler vs RK4 vs Leapfrog)
- Determinism strategy (fixed iteration order, reduction ordering)

### Research Topics
- Hamiltonian systems
- Symplectic integrators
- Floating point non-associativity
- Error accumulation in numerical methods

---

## Phase 1 — Naive O(n²) Deterministic Engine

### Goals
- Correct gravitational force implementation
- Deterministic single-threaded simulation
- Stable integration

### Implementation Details
- Structure-of-Arrays layout
- Double precision
- Velocity Verlet integrator
- Strict iteration order
- No parallelism

### Deliverables
- Two-body orbit test
- Energy over time plot
- Total momentum conservation check
- Benchmark harness

### Success Criteria
- Energy drift remains bounded over 10k+ steps
- Identical results across repeated runs

---

## Phase 2 — Profiling & Hardware Analysis

### Goals
- Identify bottlenecks
- Determine memory vs compute bound behavior

### Tools
- perf
- cachegrind
- hardware counters

### Metrics to Collect
- L1 miss rate
- LLC miss rate
- IPC
- Branch mispredicts

### Deliverables
- Profiling report
- Bottleneck analysis
- Hypothesis on optimization strategy

---

## Phase 3 — SIMD Vectorization

### Goals
- Manual AVX2/AVX-512 force calculation
- Alignment guarantees
- Loop restructuring for vector efficiency

### Deliverables
- Assembly inspection proving vector instructions
- Scalar vs SIMD benchmark table
- Speedup analysis

### Questions to Answer
- Why is speedup not theoretical max?
- Is performance memory-bound?

---

## Phase 4 — Deterministic Parallelization

### Goals
- Multi-threaded force computation
- Deterministic reduction

### Constraints
- Fixed thread count
- Static work partitioning
- Thread-local accumulation
- Ordered merge pass

### Deliverables
- Scaling curve (1–16 cores)
- Efficiency vs cores
- False sharing mitigation strategy
- Deterministic replay validation

---

## Phase 5 — Barnes–Hut Approximation

### Goals
- Octree construction
- Center of mass aggregation
- Opening angle (θ) parameterization

### Deliverables
- Accuracy vs θ analysis
- Runtime vs θ analysis
- Comparison against exact solution

### Success Criteria
- Demonstrated O(n log n) behavior
- Quantified error bounds

---

## Phase 6 — Deterministic Parallel Barnes–Hut

### Goals
- Deterministic tree construction
- Stable traversal order
- Parallel evaluation with fixed scheduling

### Deliverables
- Identical replay validation
- Performance scaling report
- Documentation of ordering guarantees

---

## Phase 7 — Numerical Stability Deep Dive

### Experiments
- float vs double comparison
- timestep sensitivity
- 100k+ step drift analysis
- Symplectic vs non-symplectic comparison

### Deliverables
- Long-term energy plots
- Error growth characterization
- Written numerical analysis summary

---

## Phase 8 — Stress & Scaling

### Goals
- Large-scale simulations (1M bodies approximate)
- Memory footprint analysis
- NUMA considerations

### Deliverables
- Peak RSS measurement
- Allocation strategy report
- Scalability breakdown

---

# Determinism Requirements

UniverseNN must:

- Produce identical results across runs with same seed
- Avoid non-deterministic reductions
- Avoid unordered container iteration
- Control thread scheduling order

If determinism breaks, it must be explained.

---

# Testing Strategy

- Unit tests for force symmetry
- Momentum conservation tests
- Two-body closed orbit test
- Deterministic replay test
- Regression test harness

---

# Benchmarking Framework

Each benchmark should record:

- N bodies
- Timesteps
- Total runtime
- Throughput (interactions/sec)
- Energy drift

Results should be reproducible.

---

# Research Resources

## Numerical Methods
- "Computational Physics" – Mark Newman
- "Numerical Recipes" (integration chapters)
- Hairer, Lubich & Wanner – *Geometric Numerical Integration*

Topics:
- Symplectic integrators
- Stability regions
- Energy conservation properties

---

## N-Body & Barnes–Hut
- Original Barnes–Hut paper (1986)
- Fast Multipole Method (Greengard & Rokhlin)
- Princeton COS126 N-body materials

---

## Floating Point
- Goldberg – "What Every Computer Scientist Should Know About Floating Point Arithmetic"
- Bruce Dawson – floating-point blog series

---

## Performance & Mechanical Sympathy
- Agner Fog optimization manuals
- Intel Intrinsics Guide
- Brendan Gregg – Systems Performance
- Ulrich Drepper – "What Every Programmer Should Know About Memory"

---

## Parallelism
- C++ memory model reference
- Herb Sutter talks on atomics
- Amdahl’s Law & Gustafson’s Law

---

# Repository Structure (Proposed)

UniverseNN/
│
├── src/
│   ├── core/
│   ├── integrators/
│   ├── parallel/
│   ├── barnes_hut/
│
├── benchmarks/
├── tests/
├── scripts/
├── docs/
│   └── rollout_plan.md
│
└── README.md

---

# Definition of Done (Project-Level)

UniverseNN is considered mature when:

- Deterministic parallel simulation works
- Barnes–Hut is implemented and benchmarked
- Energy drift is characterized
- Scaling limits are measured
- Results are documented

---

# Non-Goals

- Graphics engine
- Game engine integration
- UI focus

---

# Final Note

This project is an experiment in:

- Numerical stability under long horizons
- Deterministic parallel systems
- Hardware-aware computation

It is expected to evolve as bottlenecks and constraints are discovered.
