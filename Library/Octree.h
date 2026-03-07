#pragma once
#include "../Library/src/Models/Vector3D/Vector3D.h"
#include <cstddef>
#include <memory>

namespace Model {
	struct BoundingBox {
		Vector3D     center;
		FloatingPoint halfWidth = 0;

		int           GetOctant(Vector3D pos) const;
		BoundingBox   Subdivide(int oct)      const;
		FloatingPoint Size()                  const { return halfWidth * 2; }
	};

	struct Node {
		BoundingBox   bounds;
		Vector3D      centerOfMass = { 0, 0, 0 };
		FloatingPoint totalMass = 0;
		int           bodyIndex = -1;   // >= 0 only for leaves
		bool          isLeaf = true;
		std::unique_ptr<Node> children[8];
	};

	struct Octree {
		std::unique_ptr<Node> root;
		FloatingPoint         theta = 0.5;

		void Build(const Vector3D* positions, const FloatingPoint* masses, size_t n);
		void Insert(Node* node, size_t bodyIndex, Vector3D pos, FloatingPoint mass);
		void ComputeCenterOfMass(Node& node);
	};

}