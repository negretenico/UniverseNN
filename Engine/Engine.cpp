#include "DecisionEngine.h"
#include "PreSimulation.h"
#include "PrintManager.h"
#include "Simulation.h"
#include <CLI/CLI.hpp>
#include <chrono>
using namespace Presimulation;
using namespace Simulation;
using namespace DecisionEngine;





int main(int argc, char** argv)
{
	Config config;

	auto appPtr = Setup(config);

	CLI11_PARSE(*appPtr, argc, argv);
	Print::Banner(config.isSilent);
	Print::Conditions(config.isVerbose);
	Print::Choice(config.isSoa);

	auto engine = MakeEngine(
		config.isSoa,
		config.isParallel,
		config.isBarnesHut,
		config.numParticles);

	double totalElapsed = 0.0;
	const auto startTime = std::chrono::high_resolution_clock::now();

	engine->Run(config.numSteps, totalElapsed);

	auto endTime = std::chrono::high_resolution_clock::now();
	double wallClockTime = std::chrono::duration<double>(endTime - startTime).count();

	// Print results (main owns wall-clock; handlers own per-step timing)
	Print::Results(wallClockTime, totalElapsed, config.numSteps, config.numParticles, !config.isSilent);
}