#pragma once
#include "../Library/src/Models/Entity/HeavenlyBody.h"
#include <CLI/CLI.hpp>
#include <memory>

namespace Presimulation {
	struct Config {
		unsigned int numSteps;
		unsigned int numParticles;
		bool isSilent;
		bool isVerbose;
		bool isBarnesHut;
		bool isSoa;
		bool isParallel;
		Config() : isSilent(false), isParallel(false), isBarnesHut(false), isVerbose(false), isSoa(false), numSteps(100'000), numParticles(10'000) {};
	};
	std::unique_ptr<CLI::App> Setup(Config& config);
	Model::HeavenlyBodies CreateHeavenlyBodies(const unsigned int numParticles);
	Model::HeavenlyBodyCollection CreateHeavenlyBodyCollection(const unsigned int numParticles);
}