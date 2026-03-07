#pragma once
#include "../Library/src/Formula/GravitationalForce.h"
#include "../Library/src/Formula/Motion.h"
#include "../Library/src/Models/Entity/HeavenlyBody.h"
namespace Step {
	void PairwiseAOS(Model::HeavenlyBodies& bodies);
	void PairwiseSOA(Model::HeavenlyBodyCollection& coll);
	void ParallelPairwiseAOS(Model::HeavenlyBodies& bodies);
	void ParallelPairwiseSOA(Model::HeavenlyBodyCollection& coll);
	void BarnesHutAOS(Model::HeavenlyBodies& bodies);
	void BarnesHutSOA(Model::HeavenlyBodyCollection& coll);
	void ParallelBarnesHutAOS(Model::HeavenlyBodies& bodies);
	void ParallelBarnesHutSOA(Model::HeavenlyBodyCollection& coll);
}