#pragma once
#include "../Library/src/Models/Vector3D/Vector3D.h"
#include "Octree.h"
#include <cmath>
namespace Scientific {

	Model::Vector3D traverseForce(const Model::Node* node,
		const Model::Vector3D& bodyPos,
		const Model::FloatingPoint bodyMass,
		const int                  bodyIndex,
		const Model::FloatingPoint theta,
		const Model::FloatingPoint epsilon);
}