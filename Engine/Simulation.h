#pragma once
#include "../Library/src/Models/Entity/HeavenlyBody.h"
namespace Simulation {
	void RunSOA(unsigned int numSteps, Model::HeavenlyBodyCollection& bodies, double& totalElapsed, bool parallel);
	void RunAOS(unsigned int numSteps, Model::HeavenlyBodies& bodies, double& totalElapsed, bool parallel);
}
