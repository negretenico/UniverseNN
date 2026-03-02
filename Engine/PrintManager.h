#pragma once
namespace Print {
	void Banner(const bool isSilent);
	void Conditions(const bool isVerbose);
	void Results(double wallClockTime, double simulationTime, unsigned int numSteps, unsigned int numParticles, bool verbose);
	void Choice(const bool isSoa);
}