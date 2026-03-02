#pragma once
#include "../Vector3D/Vector3D.h"
#include <vector>
namespace Model {
	using FloatingPoint = long double;
	struct HeavenlyBody {
		FloatingPoint mass;
		Vector3D position;
		Vector3D velocity;
	};
	using HeavenlyBodies = std::vector<HeavenlyBody>;
	struct HeavenlyBodyCollection {
		std::vector<FloatingPoint> masses;
		std::vector<FloatingPoint> positionsX, positionsY, positionsZ; // when we need a Vector3D, we can construct it from these three vectors
		std::vector<FloatingPoint> velocitiesX, velocitiesY, velocitiesZ;
	};
}