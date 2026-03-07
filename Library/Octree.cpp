#pragma once
#include "pch.h"
#include "Octree.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Model {

	// ════════════════════════════════════════════════════════════════════════════
	//  BoundingBox
	// ════════════════════════════════════════════════════════════════════════════

	// Octant encoding — 3 bits, one per axis:
	//
	//   bit 0 (value 1) → x:  0 = left  (pos.x < center.x),  1 = right (pos.x >= center.x)
	//   bit 1 (value 2) → y:  0 = below (pos.y < center.y),  1 = above (pos.y >= center.y)
	//   bit 2 (value 4) → z:  0 = front (pos.z < center.z),  1 = back  (pos.z >= center.z)
	//
	//   Yields octants 0–7, consistent across GetOctant / Subdivide.

	int BoundingBox::GetOctant(Vector3D pos) const {
		int oct = 0;
		if (pos.x >= center.x) oct |= 1;
		if (pos.y >= center.y) oct |= 2;
		if (pos.z >= center.z) oct |= 4;
		return oct;
	}

	BoundingBox BoundingBox::Subdivide(int oct) const {
		assert(oct >= 0 && oct < 8 && "Octant index out of range");
		const FloatingPoint q = halfWidth * FloatingPoint(0.5);
		BoundingBox child;
		child.halfWidth = q;
		// Offset centre into the chosen octant using the same bit encoding.
		child.center.x = center.x + ((oct & 1) ? +q : -q);
		child.center.y = center.y + ((oct & 2) ? +q : -q);
		child.center.z = center.z + ((oct & 4) ? +q : -q);
		return child;
	}

	// ════════════════════════════════════════════════════════════════════════════
	//  Octree — Build
	// ════════════════════════════════════════════════════════════════════════════

	void Octree::Build(const Vector3D* positions,
		const FloatingPoint* masses,
		size_t               n)
	{
		root.reset();
		if (n == 0) return;

		// ── 1. Compute tight AABB over all positions ─────────────────────────
		FloatingPoint minX = positions[0].x, maxX = positions[0].x;
		FloatingPoint minY = positions[0].y, maxY = positions[0].y;
		FloatingPoint minZ = positions[0].z, maxZ = positions[0].z;

		for (size_t i = 1; i < n; ++i) {
			minX = std::min(minX, positions[i].x);
			maxX = std::max(maxX, positions[i].x);
			minY = std::min(minY, positions[i].y);
			maxY = std::max(maxY, positions[i].y);
			minZ = std::min(minZ, positions[i].z);
			maxZ = std::max(maxZ, positions[i].z);
		}

		// ── 2. Make the box cubic (required for θ criterion correctness) ──────
		//   Use the longest span as the side length.  A tiny pad (0.1%) ensures
		//   positions exactly on the max boundary are still inside.
		const FloatingPoint spanX = maxX - minX;
		const FloatingPoint spanY = maxY - minY;
		const FloatingPoint spanZ = maxZ - minZ;
		const FloatingPoint maxSpan = std::max({ spanX, spanY, spanZ });
		constexpr FloatingPoint PAD = FloatingPoint(1.001);

		BoundingBox rootBounds;
		rootBounds.center = Vector3D(
			(minX + maxX) * FloatingPoint(0.5),
			(minY + maxY) * FloatingPoint(0.5),
			(minZ + maxZ) * FloatingPoint(0.5)
		);
		rootBounds.halfWidth = (maxSpan * FloatingPoint(0.5)) * PAD;

		// ── 3. Allocate root and insert all bodies ────────────────────────────
		root = std::make_unique<Node>();
		root->bounds = rootBounds;

		for (size_t i = 0; i < n; ++i) {
			Insert(root.get(), i, positions[i], masses[i]);
		}

		// ── 4. Bottom-up centre-of-mass propagation ───────────────────────────
		ComputeCenterOfMass(*root);
	}

	// ════════════════════════════════════════════════════════════════════════════
	//  Octree — Insert
	// ════════════════════════════════════════════════════════════════════════════

	void Octree::Insert(Node* node,
		size_t        bodyIndex,
		Vector3D      pos,
		FloatingPoint mass)
	{
		// ── Case A: Internal node ─────────────────────────────────────────────
		if (!node->isLeaf) {
			const int oct = node->bounds.GetOctant(pos);
			if (!node->children[oct]) {
				node->children[oct] = std::make_unique<Node>();
				node->children[oct]->bounds = node->bounds.Subdivide(oct);
			}
			Insert(node->children[oct].get(), bodyIndex, pos, mass);
			return;
		}

		// ── Case B: Empty leaf ────────────────────────────────────────────────
		if (node->bodyIndex == -1) {
			node->bodyIndex = static_cast<int>(bodyIndex);
			node->centerOfMass = pos;   // will be overwritten by ComputeCenterOfMass,
			node->totalMass = mass;  // but handy during degenerate-position guard below
			return;
		}

		// ── Case C: Occupied leaf — must subdivide ────────────────────────────
		//
		//   Guard: if two bodies are numerically co-located the tree would recurse
		//   infinitely (halfWidth halves each level but GetOctant always returns
		//   the same child).  Treat them as a single super-particle once the cell
		//   is smaller than 100× machine epsilon.
		if (node->bounds.halfWidth <
			std::numeric_limits<FloatingPoint>::epsilon() * FloatingPoint(100))
		{
			// Merge into existing leaf — degenerate but safe.
			const FloatingPoint combined = node->totalMass + mass;
			// Weighted average position (not strictly needed pre-CoM pass, but
			// keeps the leaf's stored values consistent).
			node->centerOfMass = Vector3D(
				(node->centerOfMass.x * node->totalMass + pos.x * mass) / combined,
				(node->centerOfMass.y * node->totalMass + pos.y * mass) / combined,
				(node->centerOfMass.z * node->totalMass + pos.z * mass) / combined
			);
			node->totalMass = combined;
			return;
		}

		// Save the existing body's data before we overwrite the node fields.
		const int           existingIndex = node->bodyIndex;
		const Vector3D      existingPos = node->centerOfMass; // leaf CoM == body pos
		const FloatingPoint existingMass = node->totalMass;

		// Convert this leaf into an internal node.
		node->bodyIndex = -1;
		node->isLeaf = false;
		node->centerOfMass = Vector3D(0, 0, 0);
		node->totalMass = FloatingPoint(0);

		// Re-insert the displaced body.
		const int existOct = node->bounds.GetOctant(existingPos);
		if (!node->children[existOct]) {
			node->children[existOct] = std::make_unique<Node>();
			node->children[existOct]->bounds = node->bounds.Subdivide(existOct);
		}
		Insert(node->children[existOct].get(), existingIndex, existingPos, existingMass);

		// Insert the new body.
		const int newOct = node->bounds.GetOctant(pos);
		if (!node->children[newOct]) {
			node->children[newOct] = std::make_unique<Node>();
			node->children[newOct]->bounds = node->bounds.Subdivide(newOct);
		}
		Insert(node->children[newOct].get(), bodyIndex, pos, mass);
	}

	// ════════════════════════════════════════════════════════════════════════════
	//  Octree — ComputeCenterOfMass  (post-order traversal)
	// ════════════════════════════════════════════════════════════════════════════

	void Octree::ComputeCenterOfMass(Node& node) {
		// Leaf: CoM and mass were set during Insert — nothing more to do.
		if (node.isLeaf) return;

		// Post-order: recurse into children first.
		FloatingPoint totalMass = 0;
		FloatingPoint weightedX = 0;
		FloatingPoint weightedY = 0;
		FloatingPoint weightedZ = 0;

		for (auto& child : node.children) {
			if (!child) continue;
			ComputeCenterOfMass(*child);

			if (child->totalMass > FloatingPoint(0)) {
				totalMass += child->totalMass;
				weightedX += child->centerOfMass.x * child->totalMass;
				weightedY += child->centerOfMass.y * child->totalMass;
				weightedZ += child->centerOfMass.z * child->totalMass;
			}
		}

		node.totalMass = totalMass;
		if (totalMass > FloatingPoint(0)) {
			const FloatingPoint inv = FloatingPoint(1) / totalMass;
			node.centerOfMass = Vector3D(weightedX * inv,
				weightedY * inv,
				weightedZ * inv);
		}
	}

}