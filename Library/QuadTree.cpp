#include "pch.h"
#include "QuadTree.h"
#include <array>

namespace Model {
	const bool Boundary::IsWithin(Model::Vector3D point) {
		return point.x >= minX && point.x <= maxX &&
			point.y >= minY && point.y <= maxY &&
			point.z >= minZ && point.z <= maxZ;
	}

	std::vector<std::vector<Model::Vector3D>> QuadTree::Subdivide(std::vector<Model::Vector3D> points) {
		std::vector<std::vector<Model::Vector3D>> partitionedPoints(8);
		for (const auto& point : points) {
			int index = 0;
			if (point.x > (boundary.minX + boundary.maxX) / 2) index |= 1;
			if (point.y > (boundary.minY + boundary.maxY) / 2) index |= 2;
			if (point.z > (boundary.minZ + boundary.maxZ) / 2) index |= 4;
			partitionedPoints[index].push_back(point);
		}
		return partitionedPoints;
	}

	void QuadTree::Create(std::vector<Model::Vector3D> points) {
		if (points.empty() || points.size() == 1) {
			return;
		}

		auto partitionedPoints = Subdivide(points);
		double midX = (boundary.minX + boundary.maxX) / 2;
		double midY = (boundary.minY + boundary.maxY) / 2;
		double midZ = (boundary.minZ + boundary.maxZ) / 2;

		std::array<Boundary, 8> childBoundaries{
			Boundary{ boundary.minX, midX, midY, boundary.maxY, midZ, boundary.maxZ },
			Boundary{ midX, boundary.maxX, midY, boundary.maxY, midZ, boundary.maxZ },
			Boundary{ boundary.minX, midX, boundary.minY, midY, midZ, boundary.maxZ },
			Boundary{ midX, boundary.maxX, boundary.minY, midY, midZ, boundary.maxZ },
			Boundary{ boundary.minX, midX, midY, boundary.maxY, boundary.minZ, midZ },
			Boundary{ midX, boundary.maxX, midY, boundary.maxY, boundary.minZ, midZ },
			Boundary{ boundary.minX, midX, boundary.minY, midY, boundary.minZ, midZ },
			Boundary{ midX, boundary.maxX, boundary.minY, midY, boundary.minZ, midZ }
		};

		// Create child nodes
		for (int i = 0; i < 8; i++) {
			if (!partitionedPoints[i].empty()) {
				auto child = std::make_unique<QuadTree>(childBoundaries[i], partitionedPoints[i]);
				if (partitionedPoints[i].size() > 1) {
					child->Create(partitionedPoints[i]);
				}
				children.push_back(std::move(child));
			}
		}
	}
}