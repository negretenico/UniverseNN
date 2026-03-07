#include "../Library/BarnesHutTraversal.h"
#include "../Library/Octree.h"
#include "../Library/src/Formula/GravitationalForce.h"
#include "../Library/src/Formula/Motion.h"
#include "SimulationStep.h"
#include <thread>
using namespace Scientific;
namespace Step {
	constexpr Model::FloatingPoint DT = 0.001; // time step
	constexpr Model::FloatingPoint THETA = 0.5;    // opening angle
	constexpr Model::FloatingPoint EPSILON = 1e-9;   // gravitational softening

	void PairwiseAOS(Model::HeavenlyBodies& bodies) {
		const size_t n = bodies.size();
		std::vector<Model::Vector3D> forces(n, Model::Vector3D(0, 0, 0));

		// Calculate pairwise gravitational forces
		for (size_t i = 0; i < n; ++i) {
			for (size_t j = i + 1; j < n; ++j) {
				Model::Vector3D force = calculateGravitationalForce(
					bodies[i].position, bodies[j].position,
					bodies[i].mass, bodies[j].mass
				);
				forces[i] = forces[i] + force;
				forces[j] = forces[j] - force;
			}
		}

		// Update velocities and positions
		for (size_t i = 0; i < n; ++i) {
			Model::Vector3D acceleration = calculateAcceleration(forces[i], bodies[i].mass);
			bodies[i].velocity = calculateVelocity(bodies[i].velocity, acceleration, DT);
			bodies[i].position = calculatePosition(bodies[i].position, bodies[i].velocity, acceleration, DT);
		}
	}

	void PairwiseSOA(Model::HeavenlyBodyCollection& coll) {
		const size_t n = coll.masses.size();
		std::vector<Model::FloatingPoint> forceX(n, 0), forceY(n, 0), forceZ(n, 0);

		// Calculate pairwise gravitational forces
		for (size_t i = 0; i < n; ++i) {
			for (size_t j = i + 1; j < n; ++j) {
				Model::Vector3D pos_i(coll.positionsX[i], coll.positionsY[i], coll.positionsZ[i]);
				Model::Vector3D pos_j(coll.positionsX[j], coll.positionsY[j], coll.positionsZ[j]);

				Model::Vector3D force = calculateGravitationalForce(
					pos_i, pos_j,
					coll.masses[i], coll.masses[j]
				);
				forceX[i] += force.x;
				forceY[i] += force.y;
				forceZ[i] += force.z;
				forceX[j] -= force.x;
				forceY[j] -= force.y;
				forceZ[j] -= force.z;
			}
		}

		// Update velocities and positions
		for (size_t i = 0; i < n; ++i) {
			Model::Vector3D force(forceX[i], forceY[i], forceZ[i]);
			Model::Vector3D acceleration = calculateAcceleration(force, coll.masses[i]);
			Model::Vector3D velocity(coll.velocitiesX[i], coll.velocitiesY[i], coll.velocitiesZ[i]);
			Model::Vector3D position(coll.positionsX[i], coll.positionsY[i], coll.positionsZ[i]);

			Model::Vector3D newVel = calculateVelocity(velocity, acceleration, DT);
			Model::Vector3D newPos = calculatePosition(position, velocity, acceleration, DT);

			coll.velocitiesX[i] = newVel.x;
			coll.velocitiesY[i] = newVel.y;
			coll.velocitiesZ[i] = newVel.z;
			coll.positionsX[i] = newPos.x;
			coll.positionsY[i] = newPos.y;
			coll.positionsZ[i] = newPos.z;
		}
	}

	void ParallelPairwiseAOS(Model::HeavenlyBodies& bodies) {
		const size_t n = bodies.size();
		if (n == 0) return;

		std::vector<Model::Vector3D> forces(n, Model::Vector3D(0, 0, 0));
		const unsigned int numThreads = std::thread::hardware_concurrency();
		const size_t chunkSize = (n + numThreads - 1) / numThreads;

		auto worker = [&](size_t start, size_t end) {
			for (size_t i = start; i < end; ++i) {
				Model::Vector3D sum(0, 0, 0);
				for (size_t j = 0; j < n; ++j) {
					if (i == j) continue;
					sum = sum + Scientific::calculateGravitationalForce(
						bodies[i].position, bodies[j].position,
						bodies[i].mass, bodies[j].mass);
				}
				forces[i] = sum;
			}
			for (size_t i = start; i < end; ++i) {
				Model::Vector3D acc = Scientific::calculateAcceleration(forces[i], bodies[i].mass);
				bodies[i].velocity = Scientific::calculateVelocity(bodies[i].velocity, acc, DT);
				bodies[i].position = Scientific::calculatePosition(bodies[i].position, bodies[i].velocity, acc, DT);
			}
			};

		{
			std::vector<std::jthread> workers;
			workers.reserve(numThreads);
			for (unsigned int t = 0; t < numThreads; ++t) {
				size_t start = t * chunkSize;
				size_t end = std::min(start + chunkSize, n);
				if (start >= end) break;
				workers.emplace_back(worker, start, end);
			}
		}
	}

	void ParallelPairwiseSOA(Model::HeavenlyBodyCollection& coll) {
		const size_t n = coll.masses.size();
		if (n == 0) return;

		std::vector<Model::Vector3D> forces(n, Model::Vector3D(0, 0, 0));
		const unsigned int numThreads = std::thread::hardware_concurrency();
		const size_t chunkSize = (n + numThreads - 1) / numThreads;

		auto worker = [&](size_t start, size_t end) {
			for (size_t i = start; i < end; ++i) {
				Model::Vector3D pos_i(coll.positionsX[i], coll.positionsY[i], coll.positionsZ[i]);
				Model::Vector3D sum(0, 0, 0);
				for (size_t j = 0; j < n; ++j) {
					if (i == j) continue;
					Model::Vector3D pos_j(coll.positionsX[j], coll.positionsY[j], coll.positionsZ[j]);
					sum = sum + Scientific::calculateGravitationalForce(
						pos_i, pos_j, coll.masses[i], coll.masses[j]);
				}
				forces[i] = sum;
			}
			for (size_t i = start; i < end; ++i) {
				Model::Vector3D acc = Scientific::calculateAcceleration(forces[i], coll.masses[i]);
				Model::Vector3D vel(coll.velocitiesX[i], coll.velocitiesY[i], coll.velocitiesZ[i]);
				Model::Vector3D pos(coll.positionsX[i], coll.positionsY[i], coll.positionsZ[i]);
				Model::Vector3D newVel = Scientific::calculateVelocity(vel, acc, DT);
				Model::Vector3D newPos = Scientific::calculatePosition(pos, vel, acc, DT);
				coll.velocitiesX[i] = newVel.x; coll.velocitiesY[i] = newVel.y; coll.velocitiesZ[i] = newVel.z;
				coll.positionsX[i] = newPos.x; coll.positionsY[i] = newPos.y; coll.positionsZ[i] = newPos.z;
			}
			};

		{
			std::vector<std::jthread> workers;
			workers.reserve(numThreads);
			for (unsigned int t = 0; t < numThreads; ++t) {
				size_t start = t * chunkSize;
				size_t end = std::min(start + chunkSize, n);
				if (start >= end) break;
				workers.emplace_back(worker, start, end);
			}
		}
	}


	void BarnesHutAOS(Model::HeavenlyBodies& bodies) {
		const size_t n = bodies.size();
		if (n == 0) return;

		// ── [1] Flatten AOS into position/mass arrays for tree build ───────
		//   The tree build needs plain arrays.  One allocation per timestep;
		//   for very large n you'd want to persist these outside this function.
		std::vector<Model::Vector3D>      positions(n);
		std::vector<Model::FloatingPoint> masses(n);
		for (size_t i = 0; i < n; ++i) {
			positions[i] = bodies[i].position;
			masses[i] = bodies[i].mass;
		}

		// ── [2] Build octree ───────────────────────────────────────────────
		Model::Octree tree;
		tree.theta = THETA;
		tree.Build(positions.data(), masses.data(), n);

		// ── [3] Traverse: one tree walk per body ───────────────────────────
		std::vector<Model::Vector3D> forces(n, Model::Vector3D(0, 0, 0));
		for (size_t i = 0; i < n; ++i) {
			forces[i] = traverseForce(
				tree.root.get(),
				bodies[i].position,
				bodies[i].mass,
				static_cast<int>(i),
				THETA,
				EPSILON);
		}

		// ── [4] Integrate ──────────────────────────────────────────────────
		for (size_t i = 0; i < n; ++i) {
			Model::Vector3D acc = calculateAcceleration(forces[i], bodies[i].mass);
			bodies[i].velocity = calculateVelocity(bodies[i].velocity, acc, DT);
			bodies[i].position = calculatePosition(bodies[i].position, bodies[i].velocity, acc, DT);
		}
	}

	// ════════════════════════════════════════════════════════════════════════
	//  BarnesHutSOA  —  Sequential, Struct-of-Arrays
	//
	//  No flattening needed: SOA already holds separate position/mass arrays,
	//  which are passed directly to Build().
	// ════════════════════════════════════════════════════════════════════════

	void BarnesHutSOA(Model::HeavenlyBodyCollection& coll) {
		const size_t n = coll.masses.size();
		if (n == 0) return;

		// ── [1] Build position array for tree (SOA stores X/Y/Z separately) ─
		//   We need Vector3D[] for Build().  Reconstruct once per timestep.
		std::vector<Model::Vector3D> positions(n);
		for (size_t i = 0; i < n; ++i) {
			positions[i] = Model::Vector3D(
				coll.positionsX[i],
				coll.positionsY[i],
				coll.positionsZ[i]);
		}

		// ── [2] Build octree ───────────────────────────────────────────────
		Model::Octree tree;
		tree.theta = THETA;
		tree.Build(positions.data(), coll.masses.data(), n);

		// ── [3] Traverse ───────────────────────────────────────────────────
		std::vector<Model::Vector3D> forces(n, Model::Vector3D(0, 0, 0));
		for (size_t i = 0; i < n; ++i) {
			forces[i] = traverseForce(
				tree.root.get(),
				positions[i],
				coll.masses[i],
				static_cast<int>(i),
				THETA,
				EPSILON);
		}

		// ── [4] Integrate ──────────────────────────────────────────────────
		for (size_t i = 0; i < n; ++i) {
			Model::Vector3D acc = calculateAcceleration(forces[i], coll.masses[i]);
			Model::Vector3D vel(coll.velocitiesX[i], coll.velocitiesY[i], coll.velocitiesZ[i]);
			Model::Vector3D pos = positions[i];  // reuse — already constructed above

			Model::Vector3D newVel = calculateVelocity(vel, acc, DT);
			Model::Vector3D newPos = calculatePosition(pos, vel, acc, DT);

			coll.velocitiesX[i] = newVel.x;  coll.velocitiesY[i] = newVel.y;  coll.velocitiesZ[i] = newVel.z;
			coll.positionsX[i] = newPos.x;  coll.positionsY[i] = newPos.y;  coll.positionsZ[i] = newPos.z;
		}
	}

	// ════════════════════════════════════════════════════════════════════════
	//  ParallelBarnesHutAOS  —  Multithreaded, Array-of-Structs
	//
	//  Threading model:
	//    BUILD     → serial   (tree has data races if built concurrently)
	//    TRAVERSAL → parallel (tree is read-only; each body writes its own
	//                          forces[i] slot — zero sharing)
	//    INTEGRATE → parallel (each body writes its own slot — zero sharing)
	// ════════════════════════════════════════════════════════════════════════

	void ParallelBarnesHutAOS(Model::HeavenlyBodies& bodies) {
		const size_t n = bodies.size();
		if (n == 0) return;

		const unsigned int numThreads = std::thread::hardware_concurrency();
		const size_t chunkSize = (n + numThreads - 1) / numThreads;

		// ── [1] Flatten (serial) ───────────────────────────────────────────
		std::vector<Model::Vector3D>      positions(n);
		std::vector<Model::FloatingPoint> masses(n);
		for (size_t i = 0; i < n; ++i) {
			positions[i] = bodies[i].position;
			masses[i] = bodies[i].mass;
		}

		// ── [2] Build octree (serial) ──────────────────────────────────────
		Model::Octree tree;
		tree.theta = THETA;
		tree.Build(positions.data(), masses.data(), n);

		std::vector<Model::Vector3D> forces(n, Model::Vector3D(0, 0, 0));

		// ── [3] Parallel traversal ─────────────────────────────────────────
		//   The tree is fully built and immutable here.  Each thread operates
		//   on a disjoint slice of the forces[] array — no mutex needed.
		{
			std::vector<std::jthread> workers;
			workers.reserve(numThreads);
			for (unsigned int t = 0; t < numThreads; ++t) {
				const size_t start = t * chunkSize;
				const size_t end = std::min(start + chunkSize, n);
				if (start >= end) break;

				workers.emplace_back([&, start, end]() {
					for (size_t i = start; i < end; ++i) {
						forces[i] = traverseForce(
							tree.root.get(),
							bodies[i].position,
							bodies[i].mass,
							static_cast<int>(i),
							THETA,
							EPSILON);
					}
					});
			}
		} // jthread destructors join here

		// ── [4] Parallel integration ───────────────────────────────────────
		{
			std::vector<std::jthread> workers;
			workers.reserve(numThreads);
			for (unsigned int t = 0; t < numThreads; ++t) {
				const size_t start = t * chunkSize;
				const size_t end = std::min(start + chunkSize, n);
				if (start >= end) break;

				workers.emplace_back([&, start, end]() {
					for (size_t i = start; i < end; ++i) {
						Model::Vector3D acc = calculateAcceleration(forces[i], bodies[i].mass);
						bodies[i].velocity = calculateVelocity(bodies[i].velocity, acc, DT);
						bodies[i].position = calculatePosition(bodies[i].position, bodies[i].velocity, acc, DT);
					}
					});
			}
		}
	}

	// ════════════════════════════════════════════════════════════════════════
	//  ParallelBarnesHutSOA  —  Multithreaded, Struct-of-Arrays
	//
	//  Same threading model as ParallelBarnesHutAOS.
	//  SOA advantage: force traversal reads contiguous positionsX/Y/Z[]
	//  arrays — better prefetcher behaviour than AOS for large n.
	// ════════════════════════════════════════════════════════════════════════

	void ParallelBarnesHutSOA(Model::HeavenlyBodyCollection& coll) {
		const size_t n = coll.masses.size();
		if (n == 0) return;

		const unsigned int numThreads = std::thread::hardware_concurrency();
		const size_t chunkSize = (n + numThreads - 1) / numThreads;

		// ── [1] Build positions array (serial) ─────────────────────────────
		std::vector<Model::Vector3D> positions(n);
		for (size_t i = 0; i < n; ++i) {
			positions[i] = Model::Vector3D(
				coll.positionsX[i],
				coll.positionsY[i],
				coll.positionsZ[i]);
		}

		// ── [2] Build octree (serial) ──────────────────────────────────────
		Model::Octree tree;
		tree.theta = THETA;
		tree.Build(positions.data(), coll.masses.data(), n);

		std::vector<Model::Vector3D> forces(n, Model::Vector3D(0, 0, 0));

		// ── [3] Parallel traversal ─────────────────────────────────────────
		{
			std::vector<std::jthread> workers;
			workers.reserve(numThreads);
			for (unsigned int t = 0; t < numThreads; ++t) {
				const size_t start = t * chunkSize;
				const size_t end = std::min(start + chunkSize, n);
				if (start >= end) break;

				workers.emplace_back([&, start, end]() {
					for (size_t i = start; i < end; ++i) {
						forces[i] = traverseForce(
							tree.root.get(),
							positions[i],
							coll.masses[i],
							static_cast<int>(i),
							THETA,
							EPSILON);
					}
					});
			}
		}

		// ── [4] Parallel integration ───────────────────────────────────────
		{
			std::vector<std::jthread> workers;
			workers.reserve(numThreads);
			for (unsigned int t = 0; t < numThreads; ++t) {
				const size_t start = t * chunkSize;
				const size_t end = std::min(start + chunkSize, n);
				if (start >= end) break;

				workers.emplace_back([&, start, end]() {
					for (size_t i = start; i < end; ++i) {
						Model::Vector3D acc = calculateAcceleration(forces[i], coll.masses[i]);
						Model::Vector3D vel(coll.velocitiesX[i], coll.velocitiesY[i], coll.velocitiesZ[i]);

						Model::Vector3D newVel = calculateVelocity(vel, acc, DT);
						Model::Vector3D newPos = calculatePosition(positions[i], vel, acc, DT);

						coll.velocitiesX[i] = newVel.x;  coll.velocitiesY[i] = newVel.y;  coll.velocitiesZ[i] = newVel.z;
						coll.positionsX[i] = newPos.x;  coll.positionsY[i] = newPos.y;  coll.positionsZ[i] = newPos.z;
					}
					});
			}
		}
	}
}