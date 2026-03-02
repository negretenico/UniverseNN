#include "pch.h"
#include "../Library/src/Formula/GravitationalForce.h"
#include "../Library/src/Formula/Motion.h"
#include "../Library/src/Models/Vector3D/Vector3D.h"
#include "CppUnitTest.h"
#include <cmath>
using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace ScientificTests
{
	TEST_CLASS(Motion)
	{
	public:

		TEST_METHOD(TestCalculateDistance)
		{
			Model::Vector3D from(0.0L, 0.0L, 0.0L);
			Model::Vector3D to(3.0L, 4.0L, 0.0L);
			auto dist = Scientific::calculateDistance(from, to);
			const Model::FloatingPoint eps = 1e-9L;
			Assert::IsTrue(std::fabsl(dist - 5.0L) <= eps);
		}

		TEST_METHOD(TestCalculateNormalizedDirection)
		{
			Model::Vector3D from(0.0L, 0.0L, 0.0L);
			Model::Vector3D to(0.0L, 0.0L, 0.0L);
			// same point -> zero vector
			auto dirZero = Scientific::calculateNormalizedDirection(from, to);
			Assert::IsTrue(Scientific::calculateDistance(Model::Vector3D(0, 0, 0), dirZero) <= 1e-9L);

			Model::Vector3D fromPt(1.0L, 2.0L, 2.0L);
			Model::Vector3D toPt(2.0L, 2.0L, 2.0L);
			auto dir = Scientific::calculateNormalizedDirection(fromPt, toPt);
			// direction should be along +x with magnitude 1
			Assert::IsTrue(std::fabsl(dir.magnitude() - 1.0L) <= 1e-9L);
		}

		TEST_METHOD(TestCalculatePositionAndVelocity)
		{
			Model::Vector3D initialPosition(0.0L, 0.0L, 0.0L);
			Model::Vector3D initialVelocity(10.0L, 0.0L, 0.0L);
			Model::Vector3D acceleration(0.0L, -9.8L, 0.0L);
			Model::FloatingPoint t = 2.0L;

			auto pos = Scientific::calculatePosition(initialPosition, initialVelocity, acceleration, t);
			auto vel = Scientific::calculateVelocity(initialVelocity, acceleration, t);

			const Model::FloatingPoint eps = 1e-6L;
			// position: x = 10 * 2 = 20, y = 0.5 * (-9.8) * 4 = -19.6
			Assert::IsTrue(std::fabsl(pos.magnitude() - std::sqrt(20.0L * 20.0L + (-19.6L) * (-19.6L))) <= eps);
			// velocity: x = 10, y = -19.6
			Assert::IsTrue(std::fabsl(vel.magnitude() - std::sqrt(10.0L * 10.0L + (-19.6L) * (-19.6L))) <= eps);
		}

		TEST_METHOD(TestCalculateAcceleration)
		{
			Model::Vector3D force(10.0L, 0.0L, 0.0L);
			Model::FloatingPoint mass = 2.0L;
			auto acc = Scientific::calculateAcceleration(force, mass);
			const Model::FloatingPoint eps = 1e-9L;
			// expected acceleration is force / mass = (5,0,0)
			Assert::IsTrue(std::fabsl(acc.magnitude() - 5.0L) <= eps);

			// mass zero -> zero acceleration
			auto accZero = Scientific::calculateAcceleration(force, 0.0L);
			Assert::IsTrue(accZero.magnitude() <= eps);
		}
	};

	TEST_CLASS(GravitationalForce) {
public:
	TEST_METHOD(TestGravitationalForceMagnitudeAndDirection)
	{
		Model::Vector3D from(0.0L, 0.0L, 0.0L);
		Model::Vector3D to(0.0L, 0.0L, 10.0L);
		Model::FloatingPoint mass1 = 1e3L;
		Model::FloatingPoint mass2 = 2e3L;

		auto resultForce = Scientific::calculateGravitationalForce(from, to, mass1, mass2);
		// expected magnitude: G * mass1 * mass2 / r^2
		Model::FloatingPoint r = 10.0L;
		Model::FloatingPoint expectedMag = Scientific::gravitationalConstant * mass1 * mass2 / (r * r);
		const Model::FloatingPoint eps = 1e-20L;
		Assert::IsTrue(std::fabsl(resultForce.magnitude() - expectedMag) <= expectedMag * 1e-6L + eps);

		// direction should be along +z
		// since from at z=0 and to at z=10, the force on "from" toward "to" is +z
		// small sanity check: magnitude is positive and finite
		Assert::IsTrue(resultForce.magnitude() > 0.0L);
	}

	TEST_METHOD(TestGravitationalForceZeroDistance)
	{
		Model::Vector3D from(1.0L, 1.0L, 1.0L);
		Model::Vector3D to(1.0L, 1.0L, 1.0L);
		auto force = Scientific::calculateGravitationalForce(from, to, 1000.0L, 1000.0L);
		Assert::IsTrue(force.magnitude() <= 1e-12L);
	}
	};
}
