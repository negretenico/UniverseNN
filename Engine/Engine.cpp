#include "PreSimulation.h"
#include "PrintManager.h"
#include "SimulationStep.h"
#include <CLI/CLI.hpp>
#include <chrono>

using namespace Presimulation;
using namespace Step;

int main(int argc, char** argv)
{
	Config config;

	auto appPtr = Setup(config);

	CLI11_PARSE(*appPtr, argc, argv);
	Print::Banner(config.isSilent);
	Print::Conditions(config.isVerbose);
	if (config.isSoa) {
		auto bodies = Presimulation::CreateHeavenlyBodyCollection(config.numParticles);
	}
	else {
		auto bodies = CreateHeavenlyBodies(config.numParticles);
	}
	Print::Choice(config.isSoa);

	// Run simulation with timing
	auto startTime = std::chrono::high_resolution_clock::now();
	double totalElapsed = 0.0;

	if (config.isSoa) {
		auto bodies = Presimulation::CreateHeavenlyBodyCollection(config.numParticles);
		for (unsigned int i = 0; i < config.numSteps; ++i) {
			auto stepStart = std::chrono::high_resolution_clock::now();
			PairwiseSOA(bodies);
			auto stepEnd = std::chrono::high_resolution_clock::now();
			totalElapsed += std::chrono::duration<double>(stepEnd - stepStart).count();
		}
	}
	else {
		auto bodies = CreateHeavenlyBodies(config.numParticles);
		for (unsigned int i = 0; i < config.numSteps; ++i) {
			auto stepStart = std::chrono::high_resolution_clock::now();
			PairwiseAOS(bodies);
			auto stepEnd = std::chrono::high_resolution_clock::now();
			totalElapsed += std::chrono::duration<double>(stepEnd - stepStart).count();
		}
	}

	auto endTime = std::chrono::high_resolution_clock::now();
	double wallClockTime = std::chrono::duration<double>(endTime - startTime).count();

	// Print results
	Print::Results(wallClockTime, totalElapsed, config.numSteps, config.numParticles, !config.isSilent);
}