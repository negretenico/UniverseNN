#include "PreSimulation.h"
#include "PrintManager.h"
#include "Simulation.h"
#include <CLI/CLI.hpp>
#include <chrono>
using namespace Presimulation;
using namespace Simulation;



int main(int argc, char** argv)
{
	Config config;

	auto appPtr = Setup(config);

	CLI11_PARSE(*appPtr, argc, argv);
	Print::Banner(config.isSilent);
	Print::Conditions(config.isVerbose);
	Print::Choice(config.isSoa);

	// Create bodies once and delegate the stepping to handlers which will collect per-step timing.
	double totalElapsed = 0.0;
	auto startTime = std::chrono::high_resolution_clock::now();

	if (config.isSoa) {
		auto bodies = CreateHeavenlyBodyCollection(config.numParticles);
		RunSOA(config.numSteps, bodies, totalElapsed, config.isParallel);

		auto endTime = std::chrono::high_resolution_clock::now();
		double wallClockTime = std::chrono::duration<double>(endTime - startTime).count();

		// Print results (main owns wall-clock; handlers own per-step timing)
		Print::Results(wallClockTime, totalElapsed, config.numSteps, config.numParticles, !config.isSilent);
		return 0;
	}
	auto bodies = CreateHeavenlyBodies(config.numParticles);
	RunAOS(config.numSteps, bodies, totalElapsed, config.isParallel);
	auto endTime = std::chrono::high_resolution_clock::now();
	double wallClockTime = std::chrono::duration<double>(endTime - startTime).count();

	// Print results (main owns wall-clock; handlers own per-step timing)
	Print::Results(wallClockTime, totalElapsed, config.numSteps, config.numParticles, !config.isSilent);
}