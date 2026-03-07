#pragma once
#include "PreSimulation.h"
#include "SimulationStep.h"

#include <chrono>
#include <functional>
#include <memory>

// ════════════════════════════════════════════════════════════════════════════
//  Policy Tags
//
//  Empty structs — zero cost, exist only to carry intent to the compiler.
//  The three axes of variation are fully orthogonal and combinable.
// ════════════════════════════════════════════════════════════════════════════

namespace Policy {
	// Memory layout
	struct AOS {};
	struct SOA {};

	// Execution model
	struct Serial {};
	struct Parallel {};

	// Algorithm
	struct Pairwise {};
	struct BarnesHut {};
}

// ════════════════════════════════════════════════════════════════════════════
//  StepTraits
//
//  Maps (Layout, Execution, Algorithm) → the correct Step:: function.
//  All 8 combinations are listed here.  This is the ONLY place in the
//  entire codebase that knows about the mapping.  Add a new algorithm?
//  Add rows here — nothing else changes.
// ════════════════════════════════════════════════════════════════════════════

namespace DecisionEngine {

	template<typename Layout, typename Execution, typename Algorithm>
	struct StepTraits;  // intentionally undefined — unrecognised combos = compile error

	// ── AOS variants ──────────────────────────────────────────────────────
	template<> struct StepTraits<Policy::AOS, Policy::Serial, Policy::Pairwise> {
		static constexpr auto fn = &Step::PairwiseAOS;
	};
	template<> struct StepTraits<Policy::AOS, Policy::Parallel, Policy::Pairwise> {
		static constexpr auto fn = &Step::ParallelPairwiseAOS;
	};
	template<> struct StepTraits<Policy::AOS, Policy::Serial, Policy::BarnesHut> {
		static constexpr auto fn = &Step::BarnesHutAOS;
	};
	template<> struct StepTraits<Policy::AOS, Policy::Parallel, Policy::BarnesHut> {
		static constexpr auto fn = &Step::ParallelBarnesHutAOS;
	};

	// ── SOA variants ──────────────────────────────────────────────────────
	template<> struct StepTraits<Policy::SOA, Policy::Serial, Policy::Pairwise> {
		static constexpr auto fn = &Step::PairwiseSOA;
	};
	template<> struct StepTraits<Policy::SOA, Policy::Parallel, Policy::Pairwise> {
		static constexpr auto fn = &Step::ParallelPairwiseSOA;
	};
	template<> struct StepTraits<Policy::SOA, Policy::Serial, Policy::BarnesHut> {
		static constexpr auto fn = &Step::BarnesHutSOA;
	};
	template<> struct StepTraits<Policy::SOA, Policy::Parallel, Policy::BarnesHut> {
		static constexpr auto fn = &Step::ParallelBarnesHutSOA;
	};

	// ════════════════════════════════════════════════════════════════════════
	//  BodyTraits
	//
	//  Maps Layout → the concrete body container type.
	//  DecisionEngine uses this to hold bodies with the right type without
	//  the caller ever mentioning HeavenlyBodies or HeavenlyBodyCollection.
	// ════════════════════════════════════════════════════════════════════════

	template<typename Layout> struct BodyTraits;

	template<> struct BodyTraits<Policy::AOS> {
		using type = Model::HeavenlyBodies;
		static type Create(size_t n) { return Presimulation::CreateHeavenlyBodies(n); }
	};
	template<> struct BodyTraits<Policy::SOA> {
		using type = Model::HeavenlyBodyCollection;
		static type Create(size_t n) { return Presimulation::CreateHeavenlyBodyCollection(n); }
	};

	// ════════════════════════════════════════════════════════════════════════
	//  IEngine
	//
	//  Type-erased interface so main() can hold any engine in one variable,
	//  regardless of its template parameters.
	// ════════════════════════════════════════════════════════════════════════

	struct IEngine {
		virtual ~IEngine() = default;
		virtual void Run(size_t numSteps, double& totalElapsed) = 0;
	};

	// ════════════════════════════════════════════════════════════════════════
	//  DecisionEngine<Layout, Execution, Algorithm>
	//
	//  Knows exactly ONE step function (resolved at compile time via
	//  StepTraits).  No conditionals.  No virtual dispatch in the hot loop.
	//  Owns its body data.
	// ════════════════════════════════════════════════════════════════════════

	template<typename Layout, typename Execution, typename Algorithm>
	class DecisionEngine final : public IEngine {
		using Bodies = typename BodyTraits<Layout>::type;
		using Traits = StepTraits<Layout, Execution, Algorithm>;
		using StepFn = decltype(Traits::fn);

		Bodies  bodies_;

	public:
		explicit DecisionEngine(size_t n)
			: bodies_(BodyTraits<Layout>::Create(n)) {
		}

		void Run(size_t numSteps, double& totalElapsed) override {
			totalElapsed = 0.0;
			for (size_t step = 0; step < numSteps; ++step) {
				auto t0 = std::chrono::high_resolution_clock::now();
				Traits::fn(bodies_);                          // ← single resolved call
				auto t1 = std::chrono::high_resolution_clock::now();
				totalElapsed += std::chrono::duration<double>(t1 - t0).count();
			}
		}
	};

	// ════════════════════════════════════════════════════════════════════════
	//  MakeEngine  —  the ONE place runtime booleans are consumed
	//
	//  Translates runtime config → compile-time policy tags, returns a
	//  type-erased IEngine.  After this function returns, the rest of main
	//  is completely policy-agnostic.
	// ════════════════════════════════════════════════════════════════════════

	inline std::unique_ptr<IEngine> MakeEngine(
		bool   isSoa,
		bool   isParallel,
		bool   isBarnesHut,
		size_t numParticles)
	{
		// Dispatch table: 8 combinations, each instantiates the matching
		// DecisionEngine specialisation.  Add new policies?  Add rows here.
		if (!isSoa && !isParallel && !isBarnesHut)
			return std::make_unique<DecisionEngine<Policy::AOS, Policy::Serial, Policy::Pairwise >>(numParticles);
		if (!isSoa && !isParallel && isBarnesHut)
			return std::make_unique<DecisionEngine<Policy::AOS, Policy::Serial, Policy::BarnesHut>>(numParticles);
		if (!isSoa && isParallel && !isBarnesHut)
			return std::make_unique<DecisionEngine<Policy::AOS, Policy::Parallel, Policy::Pairwise >>(numParticles);
		if (!isSoa && isParallel && isBarnesHut)
			return std::make_unique<DecisionEngine<Policy::AOS, Policy::Parallel, Policy::BarnesHut>>(numParticles);
		if (isSoa && !isParallel && !isBarnesHut)
			return std::make_unique<DecisionEngine<Policy::SOA, Policy::Serial, Policy::Pairwise >>(numParticles);
		if (isSoa && !isParallel && isBarnesHut)
			return std::make_unique<DecisionEngine<Policy::SOA, Policy::Serial, Policy::BarnesHut>>(numParticles);
		if (isSoa && isParallel && !isBarnesHut)
			return std::make_unique<DecisionEngine<Policy::SOA, Policy::Parallel, Policy::Pairwise >>(numParticles);

		// isSoa && isParallel && isBarnesHut — last case, no if needed
		return std::make_unique<DecisionEngine<Policy::SOA, Policy::Parallel, Policy::BarnesHut>>(numParticles);
	}

}