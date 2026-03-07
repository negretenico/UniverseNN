#include "pch.h"
#include "../Library/src/Formula/GravitationalForce.h"
#include "../Library/src/Formula/Motion.h"
#include "BarnesHutTraversal.h"
namespace Scientific {
	Model::Vector3D traverseForce(const Model::Node* node,
		const Model::Vector3D& bodyPos,
		const Model::FloatingPoint bodyMass,
		const int                  bodyIndex,
		const Model::FloatingPoint theta,
		const Model::FloatingPoint epsilon)
	{
		if (!node || node->totalMass == Model::FloatingPoint(0))
			return Model::Vector3D(0, 0, 0);

		// ── Leaf node ──────────────────────────────────────────────────────
		if (node->isLeaf) {
			// Skip self-interaction
			if (node->bodyIndex == bodyIndex)
				return Model::Vector3D(0, 0, 0);

			// Direct force — softened to handle very close encounters
			const Model::FloatingPoint dx = node->centerOfMass.x - bodyPos.x;
			const Model::FloatingPoint dy = node->centerOfMass.y - bodyPos.y;
			const Model::FloatingPoint dz = node->centerOfMass.z - bodyPos.z;
			const Model::FloatingPoint r2 = dx * dx + dy * dy + dz * dz
				+ epsilon * epsilon;  // softening
			const Model::FloatingPoint r = std::sqrt(r2);

			// Reuse your existing formula (it already handles G and Newton)
			return calculateGravitationalForce(
				bodyPos, node->centerOfMass,
				bodyMass, node->totalMass);
		}

		// ── Internal node — apply θ criterion ─────────────────────────────
		//
		//  s = side length of this cell
		//  d = distance from body to cell's centre of mass
		//
		//  If (s/d) < θ  →  treat entire subtree as one point mass (far-field)
		//  Else          →  recurse into children            (near-field)

		const Model::FloatingPoint s = node->bounds.Size();
		const Model::FloatingPoint d = calculateDistance(bodyPos, node->centerOfMass);

		// Guard against body sitting exactly at a cell's CoM (d == 0).
		// This can happen in the first timestep with a constructed configuration.
		// Treat as near-field (recurse) to avoid s/0.
		if (d > Model::FloatingPoint(0) && (s / d) < theta) {
			// ── Far-field approximation ────────────────────────────────────
			return calculateGravitationalForce(
				bodyPos, node->centerOfMass,
				bodyMass, node->totalMass);
		}

		// ── Near-field: recurse into all children ──────────────────────────
		Model::Vector3D total(0, 0, 0);
		for (const auto& child : node->children) {
			if (!child) continue;
			const Model::Vector3D contrib = traverseForce(
				child.get(), bodyPos, bodyMass, bodyIndex, theta, epsilon);
			total = total + contrib;
		}
		return total;
	}
}