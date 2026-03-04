#include "pch.h"
#include "../Library/src/Formula/GravitationalForce.h"
#include "../Library/src/Formula/Motion.h"
#include "../Library/src/Models/Vector3D/Vector3D.h"
#include "../Library/QuadTree.h"
#include "CppUnitTest.h"
#include <cmath>
#include <functional>
using namespace Microsoft::VisualStudio::CppUnitTestFramework;
namespace QuadTreeTests {
	TEST_CLASS(QuadTree) {
	private:
		// Helper function to count total points in tree
		int CountPointsInTree(const Model::QuadTree& tree) const {
			int count = tree.points.size();
			for (const auto& child : tree.children) {
				count += CountPointsInTree(*child);
			}
			return count;
		}

		// Helper function to verify all points are within their boundaries
		bool VerifyPointsInBoundaries(const Model::QuadTree& tree) const {
			for (const auto& point : tree.points) {
				// Cannot use IsWithin on const Boundary, so do manual check
				if (!(point.x >= tree.boundary.minX && point.x <= tree.boundary.maxX &&
					point.y >= tree.boundary.minY && point.y <= tree.boundary.maxY &&
					point.z >= tree.boundary.minZ && point.z <= tree.boundary.maxZ)) {
					return false;
				}
			}
			for (const auto& child : tree.children) {
				if (!VerifyPointsInBoundaries(*child)) {
					return false;
				}
			}
			return true;
		}

	public:
		// ===== Boundary Tests =====

		TEST_METHOD(Boundary_IsWithin_PointAtCenter_ReturnsTrue) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Vector3D point(5.0, 5.0, 5.0);
			Assert::IsTrue(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_PointAtCorner_ReturnsTrue) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Vector3D point(0.0, 0.0, 0.0);
			Assert::IsTrue(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_PointAtMaxCorner_ReturnsTrue) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Vector3D point(10.0, 10.0, 10.0);
			Assert::IsTrue(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_PointOutsideX_ReturnsFalse) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Vector3D point(11.0, 5.0, 5.0);
			Assert::IsFalse(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_PointOutsideY_ReturnsFalse) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Vector3D point(5.0, -1.0, 5.0);
			Assert::IsFalse(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_PointOutsideZ_ReturnsFalse) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Vector3D point(5.0, 5.0, 15.0);
			Assert::IsFalse(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_PointOutsideAllAxes_ReturnsFalse) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Vector3D point(-5.0, -5.0, -5.0);
			Assert::IsFalse(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_NegativeBoundary_WorksCorrectly) {
			Model::Boundary boundary{ -10.0, 0.0, -10.0, 0.0, -10.0, 0.0 };
			Model::Vector3D point(-5.0, -5.0, -5.0);
			Assert::IsTrue(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_NegativeBoundaryOutside_ReturnsFalse) {
			Model::Boundary boundary{ -10.0, 0.0, -10.0, 0.0, -10.0, 0.0 };
			Model::Vector3D point(5.0, -5.0, -5.0);
			Assert::IsFalse(boundary.IsWithin(point));
		}

		TEST_METHOD(Boundary_IsWithin_FloatingPointValues_WorksCorrectly) {
			Model::Boundary boundary{ 0.5, 10.5, 0.5, 10.5, 0.5, 10.5 };
			Model::Vector3D point(5.5, 5.5, 5.5);
			Assert::IsTrue(boundary.IsWithin(point));
		}

		// ===== Subdivision Tests =====

		TEST_METHOD(Subdivide_SinglePoint_ReturnsZeroChildren) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(5.0, 5.0, 5.0));

			Model::QuadTree tree(boundary, points);
			auto result = tree.Subdivide(points);

			// Verify only one partition has the point
			int nonEmptyPartitions = 0;
			for (const auto& partition : result) {
				if (!partition.empty()) {
					nonEmptyPartitions++;
				}
			}
			Assert::AreEqual(1, nonEmptyPartitions);
		}

		TEST_METHOD(Subdivide_EightPoints_EachOctantOne_ReturnsEightPartitions) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			// Create one point in each octant
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));  // octant 0
			points.push_back(Model::Vector3D(8.0, 6.0, 6.0));  // octant 1
			points.push_back(Model::Vector3D(2.0, 2.0, 6.0));  // octant 2
			points.push_back(Model::Vector3D(8.0, 2.0, 6.0));  // octant 3
			points.push_back(Model::Vector3D(2.0, 6.0, 2.0));  // octant 4
			points.push_back(Model::Vector3D(8.0, 6.0, 2.0));  // octant 5
			points.push_back(Model::Vector3D(2.0, 2.0, 2.0));  // octant 6
			points.push_back(Model::Vector3D(8.0, 2.0, 2.0));  // octant 7

			Model::QuadTree tree(boundary, points);
			auto result = tree.Subdivide(points);

			// Verify all 8 partitions have exactly one point each
			Assert::AreEqual(8, (int)result.size());
			for (const auto& partition : result) {
				Assert::AreEqual(1, (int)partition.size());
			}
		}

		TEST_METHOD(Subdivide_MultiplePointsSameOctant_CorrectPartitioning) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			// Multiple points in first octant
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));
			points.push_back(Model::Vector3D(3.0, 7.0, 7.0));
			points.push_back(Model::Vector3D(4.0, 8.0, 8.0));

			Model::QuadTree tree(boundary, points);
			auto result = tree.Subdivide(points);

			int totalPoints = 0;
			for (const auto& partition : result) {
				totalPoints += partition.size();
			}
			Assert::AreEqual(3, totalPoints);
			Assert::AreEqual(3, (int)result[0].size());
		}

		TEST_METHOD(Subdivide_PointAtMidplane_CorrectOctant) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(5.0, 5.0, 5.0)); // exactly at midpoint

			Model::QuadTree tree(boundary, points);
			auto result = tree.Subdivide(points);

			// Point at midpoint should go to octant 0 (all bits 0)
			// since the condition is > not >=
			Assert::AreEqual(1, (int)result[0].size());
		}

		// ===== QuadTree Creation Tests =====

		TEST_METHOD(Create_EmptyPoints_NoChildren) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(0, (int)tree.children.size());
		}

		TEST_METHOD(Create_SinglePoint_NoChildren) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(5.0, 5.0, 5.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(0, (int)tree.children.size());
		}

		TEST_METHOD(Create_TwoPointsDifferentOctants_TwoChildren) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));
			points.push_back(Model::Vector3D(8.0, 6.0, 6.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(2, (int)tree.children.size());
		}

		TEST_METHOD(Create_TwoPointsSameOctant_OneChild) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));
			points.push_back(Model::Vector3D(3.0, 7.0, 7.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(1, (int)tree.children.size());
		}

		TEST_METHOD(Create_EightPointsEachOctant_EightChildren) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));  
			points.push_back(Model::Vector3D(8.0, 6.0, 6.0));  
			points.push_back(Model::Vector3D(2.0, 2.0, 6.0));  
			points.push_back(Model::Vector3D(8.0, 2.0, 6.0));  
			points.push_back(Model::Vector3D(2.0, 6.0, 2.0));  
			points.push_back(Model::Vector3D(8.0, 6.0, 2.0));  
			points.push_back(Model::Vector3D(2.0, 2.0, 2.0));  
			points.push_back(Model::Vector3D(8.0, 2.0, 2.0));  

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(8, (int)tree.children.size());
		}

		TEST_METHOD(Create_MultiplePointsPerOctant_CorrectHierarchy) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			// First octant with multiple points
			points.push_back(Model::Vector3D(1.0, 7.0, 7.0));
			points.push_back(Model::Vector3D(2.0, 8.0, 8.0));
			points.push_back(Model::Vector3D(3.0, 9.0, 9.0));
			// Second octant
			points.push_back(Model::Vector3D(9.0, 6.0, 6.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(2, (int)tree.children.size());
			// First child should have subdivisions
			Assert::IsTrue(tree.children[0]->children.size() > 0 || tree.children[0]->points.size() > 0);
		}

		TEST_METHOD(Create_DeepHierarchy_MultipleLevel) {
			Model::Boundary boundary{ 0.0, 100.0, 0.0, 100.0, 0.0, 100.0 };
			Model::Points points;
			// Create many points in a concentrated area to force deep subdivision
			for (int i = 0; i < 10; ++i) {
				points.push_back(Model::Vector3D(10.0 + i * 0.5, 10.0 + i * 0.5, 10.0 + i * 0.5));
			}

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			// Verify hierarchy is created (should have children)
			Assert::IsTrue(tree.children.size() > 0);
			// Verify at least one level of subdivision
			bool hasGrandchildren = false;
			for (const auto& child : tree.children) {
				if (child->children.size() > 0) {
					hasGrandchildren = true;
					break;
				}
			}
			Assert::IsTrue(hasGrandchildren);
		}

		// ===== Boundary Partition Tests =====

		TEST_METHOD(Create_ChildBoundariesCorrect_NonOverlapping) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			// Eight points to create all children
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));  
			points.push_back(Model::Vector3D(8.0, 6.0, 6.0));  
			points.push_back(Model::Vector3D(2.0, 2.0, 6.0));  
			points.push_back(Model::Vector3D(8.0, 2.0, 6.0));  
			points.push_back(Model::Vector3D(2.0, 6.0, 2.0));  
			points.push_back(Model::Vector3D(8.0, 6.0, 2.0));  
			points.push_back(Model::Vector3D(2.0, 2.0, 2.0));  
			points.push_back(Model::Vector3D(8.0, 2.0, 2.0));  

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			// Verify all children boundaries are within parent
			for (const auto& child : tree.children) {
				Assert::IsTrue(child->boundary.minX >= boundary.minX);
				Assert::IsTrue(child->boundary.maxX <= boundary.maxX);
				Assert::IsTrue(child->boundary.minY >= boundary.minY);
				Assert::IsTrue(child->boundary.maxY <= boundary.maxY);
				Assert::IsTrue(child->boundary.minZ >= boundary.minZ);
				Assert::IsTrue(child->boundary.maxZ <= boundary.maxZ);
			}
		}

		TEST_METHOD(Create_ChildBoundariesSizeCorrect_HalfOfParent) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));
			points.push_back(Model::Vector3D(8.0, 6.0, 6.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			double parentWidth = boundary.maxX - boundary.minX;
			double parentHeight = boundary.maxY - boundary.minY;
			double parentDepth = boundary.maxZ - boundary.minZ;

			for (const auto& child : tree.children) {
				double childWidth = child->boundary.maxX - child->boundary.minX;
				double childHeight = child->boundary.maxY - child->boundary.minY;
				double childDepth = child->boundary.maxZ - child->boundary.minZ;

				Assert::AreEqual(parentWidth / 2.0, childWidth, 1e-10);
				Assert::AreEqual(parentHeight / 2.0, childHeight, 1e-10);
				Assert::AreEqual(parentDepth / 2.0, childDepth, 1e-10);
			}
		}

		// ===== Point Distribution Tests =====

		TEST_METHOD(Create_AllPointsAccounted_InTreeStructure) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points originalPoints;
			originalPoints.push_back(Model::Vector3D(2.0, 6.0, 6.0));
			originalPoints.push_back(Model::Vector3D(8.0, 6.0, 6.0));
			originalPoints.push_back(Model::Vector3D(2.0, 2.0, 6.0));
			originalPoints.push_back(Model::Vector3D(8.0, 2.0, 6.0));

			Model::QuadTree tree(boundary, originalPoints);
			tree.Create(originalPoints);

			// Count total points in tree structure
			int totalPoints = CountPointsInTree(tree);
			Assert::AreEqual((int)originalPoints.size(), totalPoints);
		}

		TEST_METHOD(Create_PointsInCorrectBoundaries_AllWithinBounds) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(2.0, 6.0, 6.0));
			points.push_back(Model::Vector3D(8.0, 6.0, 6.0));
			points.push_back(Model::Vector3D(2.0, 2.0, 6.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			// Verify all points in all nodes are within their boundaries
			Assert::IsTrue(VerifyPointsInBoundaries(tree));
		}

		// ===== Edge Cases =====

		TEST_METHOD(Create_LargeCoordinates_WorksCorrectly) {
			Model::Boundary boundary{ 0.0, 1000000.0, 0.0, 1000000.0, 0.0, 1000000.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(100000.0, 500000.0, 500000.0));
			points.push_back(Model::Vector3D(900000.0, 500000.0, 500000.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(2, (int)tree.children.size());
		}

		TEST_METHOD(Create_SmallCoordinates_WorksCorrectly) {
			Model::Boundary boundary{ 0.0, 0.001, 0.0, 0.001, 0.0, 0.001 };
			Model::Points points;
			points.push_back(Model::Vector3D(0.0002, 0.0008, 0.0008));
			points.push_back(Model::Vector3D(0.0008, 0.0008, 0.0008));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(2, (int)tree.children.size());
		}

		TEST_METHOD(Create_NegativeCoordinates_WorksCorrectly) {
			Model::Boundary boundary{ -10.0, 10.0, -10.0, 10.0, -10.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(-5.0, 5.0, 5.0));
			points.push_back(Model::Vector3D(5.0, 5.0, 5.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(2, (int)tree.children.size());
		}

		TEST_METHOD(Create_NonUniformBoundary_WorksCorrectly) {
			Model::Boundary boundary{ 0.0, 100.0, 0.0, 50.0, 0.0, 200.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(25.0, 12.5, 50.0));
			points.push_back(Model::Vector3D(75.0, 37.5, 150.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			Assert::AreEqual(2, (int)tree.children.size());
		}

		TEST_METHOD(Create_IdenticalPoints_SingleChild) {
			Model::Boundary boundary{ 0.0, 10.0, 0.0, 10.0, 0.0, 10.0 };
			Model::Points points;
			points.push_back(Model::Vector3D(5.0, 5.0, 5.0));
			points.push_back(Model::Vector3D(5.0, 5.0, 5.0));
			points.push_back(Model::Vector3D(5.0, 5.0, 5.0));

			Model::QuadTree tree(boundary, points);
			tree.Create(points);

			// All identical points go to same octant, creating one child
			// But child has 3 points, so it won't subdivide further
			Assert::AreEqual(1, (int)tree.children.size());
		}
	};
}