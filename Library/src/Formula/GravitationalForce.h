#pragma once
#include "../Models/Vector3D/Vector3D.h"
#include "./Motion.h"
namespace Scientific {
	constexpr Model::FloatingPoint gravitationalConstant = 6.67430e-11; // in m^3 kg^-1 s^-2
	inline Model::Vector3D calculateGravitationalForce(const Model::Vector3D& from, const Model::Vector3D& to, Model::FloatingPoint mass1, Model::FloatingPoint mass2) {
		Model::FloatingPoint distance = calculateDistance(from, to);
		if (distance == 0) {
			return Model::Vector3D(0.0, 0.0, 0.0);
		}
		Model::FloatingPoint forceMagnitude = (gravitationalConstant * mass1 * mass2) / (distance * distance); // F = G * (m1 * m2) / r^2
		Model::Vector3D forceDirection = calculateNormalizedDirection(from, to);
		return forceDirection * forceMagnitude; // F = F * direction
	}
}