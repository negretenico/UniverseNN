#pragma once
#include <cmath>
#include <vector>
namespace Model {
	using FloatingPoint = long double;
	struct Vector3D {
		FloatingPoint x, y, z;
		Vector3D() = default;
		Vector3D(FloatingPoint x, FloatingPoint y, FloatingPoint z) : x(x), y(y), z(z) {};
		Vector3D operator+(const Vector3D& other) const {
			return Vector3D(x + other.x, y + other.y, z + other.z);
		};
		Vector3D operator-(const Vector3D& other) const {
			return Vector3D(x - other.x, y - other.y, z - other.z);
		};
		Vector3D operator*(FloatingPoint scalar) const {
			return Vector3D(x * scalar, y * scalar, z * scalar);
		};
		Vector3D operator/(FloatingPoint scalar) const {
			return Vector3D(x / scalar, y / scalar, z / scalar);
		};
		FloatingPoint magnitude() const {
			return std::sqrt(x * x + y * y + z * z);
		};
	};
}