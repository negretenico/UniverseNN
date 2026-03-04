#pragma once
#include "../Library/src/Models/Vector3D/Vector3D.h"
#include <memory>
#include <vector>

namespace Model {
	using Points = std::vector<Model::Vector3D>;
	struct Boundary {
		double minX, maxX;
		double minY, maxY;
		double minZ, maxZ;
		const bool IsWithin(Model::Vector3D point);
	};

	struct QuadTree {
		QuadTree(const Boundary& boundary, Points points)
			: boundary(boundary), points(points) {
		}

		std::vector<std::vector<Model::Vector3D>> Subdivide(Points points);
		void Create(Points points);

		Boundary boundary;
		Points points;
		std::vector<std::unique_ptr<QuadTree>> children;
	};
}