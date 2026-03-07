#include "Simulation.h"
#include "SimulationStep.h" 
#include <chrono>

using namespace Step;
namespace Simulation {
	void RunSOA(unsigned int numSteps, Model::HeavenlyBodyCollection& bodies, double& totalElapsed, bool parallel) {
		auto stepFn = parallel
			? +[](Model::HeavenlyBodyCollection& b) { ParallelPairwiseSOA(b); }
		: +[](Model::HeavenlyBodyCollection& b) { PairwiseSOA(b); };
		for (unsigned int i = 0; i < numSteps; ++i) {
			auto stepStart = std::chrono::high_resolution_clock::now();
			stepFn(bodies);
			auto stepEnd = std::chrono::high_resolution_clock::now();
			totalElapsed += std::chrono::duration<double>(stepEnd - stepStart).count();
		}
	}
	void RunAOS(unsigned int numSteps, Model::HeavenlyBodies& bodies, double& totalElapsed, bool parallel) {
		auto  stepFn = parallel
			? +[](Model::HeavenlyBodies& b) { ParallelPairwiseAOS(b); }
		: +[](Model::HeavenlyBodies& b) { PairwiseAOS(b); };

		for (unsigned int i = 0; i < numSteps; ++i) {
			auto stepStart = std::chrono::high_resolution_clock::now();
			stepFn(bodies);
			auto stepEnd = std::chrono::high_resolution_clock::now();
			totalElapsed += std::chrono::duration<double>(stepEnd - stepStart).count();
		}
	}
}