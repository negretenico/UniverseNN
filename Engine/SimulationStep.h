#pragma once
#include "../Library/src/Formula/GravitationalForce.h"
#include "../Library/src/Formula/Motion.h"
#include "../Library/src/Models/Entity/HeavenlyBody.h"
namespace Step {
	void PairwiseAOS(Model::HeavenlyBodies& bodies);
	void PairwiseSOA(Model::HeavenlyBodyCollection& coll);
	void ParallelPairwiseAOS(Model::HeavenlyBodies& bodies);
	void ParallelPairwiseSOA(Model::HeavenlyBodyCollection& coll);
}