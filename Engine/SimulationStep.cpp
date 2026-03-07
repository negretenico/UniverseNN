#include "../Library/src/Formula/GravitationalForce.h"
#include "../Library/src/Formula/Motion.h"
#include "SimulationStep.h"
#include <thread>
using namespace Scientific;
namespace Step {
	constexpr Model::FloatingPoint DT = 0.001; // time step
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

}