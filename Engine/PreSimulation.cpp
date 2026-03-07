#include "../Library/src/Models/Entity/HeavenlyBody.h"
#include "PreSimulation.h"
#include <CLI/CLI.hpp>
#include <memory>
#include <random>

namespace Presimulation {
	std::unique_ptr<CLI::App> Setup(Config& config) {

		auto appPtr = std::make_unique<CLI::App>("PreSimulation", "presimulation");
		appPtr->add_flag("-s,--silent", config.isSilent, "Run the simulation without printing any output");
		appPtr->add_flag("-v,--verbose", config.isVerbose, "Run the simulation with detailed output");
		appPtr->add_flag("-b", config.isBarnesHut, "Run the simulation with barneshut optimzation");
		appPtr->add_flag("-p,--parallel", config.isParallel, "Run the simulation with multiple threads");
		appPtr->add_flag("-l", config.isSoa, "Use Structure of Arrays (SoA) for particle data");
		appPtr->add_option("--steps", config.numSteps, "Number of simulation steps to run")->check(CLI::PositiveNumber);
		appPtr->add_option("--particles", config.numParticles, "Number of particles in the simulation")->check(CLI::PositiveNumber);
		return appPtr;
	}
	Model::HeavenlyBodyCollection CreateHeavenlyBodyCollection(const unsigned int numParticles) {
		Model::HeavenlyBodyCollection coll;
		std::mt19937 gen(std::random_device{}());
		std::uniform_real_distribution<> massDist(0.5, 2.0);
		std::uniform_real_distribution<> posDist(-100.0, 100.0);
		std::uniform_real_distribution<> velDist(-1.0, 1.0);

		for (unsigned int i = 0; i < numParticles; ++i) {
			coll.masses.push_back(massDist(gen));
			coll.positionsX.push_back(posDist(gen));
			coll.positionsY.push_back(posDist(gen));
			coll.positionsZ.push_back(posDist(gen));
			coll.velocitiesX.push_back(velDist(gen));
			coll.velocitiesY.push_back(velDist(gen));
			coll.velocitiesZ.push_back(velDist(gen));
		}
		return coll;
	};
	Model::HeavenlyBodies CreateHeavenlyBodies(const unsigned int numParticles)
	{
		Model::HeavenlyBodies bodies(numParticles);
		std::mt19937 gen(std::random_device{}());
		std::uniform_real_distribution<> massDist(0.5, 2.0);
		std::uniform_real_distribution<> posDist(-100.0, 100.0);
		std::uniform_real_distribution<> velDist(-1.0, 1.0);

		for (unsigned int i = 0; i < numParticles; ++i) {
			bodies[i].mass = massDist(gen);
			bodies[i].position = Model::Vector3D(posDist(gen), posDist(gen), posDist(gen));
			bodies[i].velocity = Model::Vector3D(velDist(gen), velDist(gen), velDist(gen));
		}
		return bodies;
	}
}