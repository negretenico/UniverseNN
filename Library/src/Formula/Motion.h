#pragma once
#include "../Models/Vector3D/Vector3D.h"
namespace Scientific {
	inline Model::FloatingPoint calculateDistance(const Model::Vector3D& from, const Model::Vector3D& to) {
		Model::Vector3D delta = to - from;
		return delta.magnitude(); // Distance is the magnitude of the difference between the two vectors
	}
	inline Model::Vector3D calculateNormalizedDirection(const Model::Vector3D& from, const Model::Vector3D& to) {
		Model::Vector3D delta = to - from;
		Model::FloatingPoint distance = delta.magnitude();
		if (distance == 0) {
			return Model::Vector3D(0.0, 0.0, 0.0);
		}
		return delta / distance; // Normalize the vector
	}
	inline Model::Vector3D calculatePosition(const Model::Vector3D& initialPosition, const Model::Vector3D& initialVelocity, const Model::Vector3D& acceleration, Model::FloatingPoint time) {
		return initialPosition + (initialVelocity * time) + (acceleration * (0.5 * time * time)); // P = P0 + V0 * t + 0.5 * a * t^2
	}
	inline Model::Vector3D calculateVelocity(const Model::Vector3D& initialVelocity, const Model::Vector3D& acceleration, Model::FloatingPoint time) {
		return initialVelocity + (acceleration * time); // V = V0 + a * t
	}
	inline Model::Vector3D calculateAcceleration(const Model::Vector3D& force, Model::FloatingPoint mass) {
		if (mass == 0) {
			return Model::Vector3D(0.0, 0.0, 0.0);
		}
		return force / mass; // a = F / m
	}
}