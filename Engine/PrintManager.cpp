#include "PrintManager.h"
#include <cstdio>
#include <print>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
namespace Print {
	void Banner(const bool isSilent) {
		if (isSilent) return;
		std::print("=====================================\n");
		std::print("|			Universe NN				|\n");
		std::print("=====================================\n");
	}
	void Conditions(const bool isVerbose) {
		std::print("System Information:\n");

		// Logical processors
		SYSTEM_INFO si;
		GetSystemInfo(&si);
		std::print("  Processors: {}\n", si.dwNumberOfProcessors);

		// L1 cache size
		DWORD bufSize = 0;
		if (!GetLogicalProcessorInformation(nullptr, &bufSize) && GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
			std::vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> buffer(bufSize / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION));
			if (GetLogicalProcessorInformation(buffer.data(), &bufSize)) {
				DWORD l1 = 0;
				for (const auto& info : buffer) {
					if (info.Relationship == RelationCache && info.Cache.Level == 1 && info.Cache.Type == CacheData) {
						if (info.Cache.Size > l1) l1 = info.Cache.Size;
					}
				}
				if (l1 > 0) std::print("  L1 Cache: {} KB\n", l1 / 1024);
			}
		}
		if (!isVerbose) return;

		// CPU frequency from registry
		HKEY hKey = nullptr;
		if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
			DWORD mhz = 0;
			DWORD size = sizeof(mhz);
			if (RegQueryValueExA(hKey, "~MHz", nullptr, nullptr, reinterpret_cast<LPBYTE>(&mhz), &size) == ERROR_SUCCESS && mhz > 0) {
				std::print("  CPU Frequency: {} MHz\n", mhz);
			}
			RegCloseKey(hKey);
		}
		std::print("\n");
	}

	void Results(double wallClockTime, double simulationTime, unsigned int numSteps, unsigned int numParticles, bool verbose) {
		std::print("\n=====================================\n");
		std::print("Simulation Results:\n");
		std::print("=====================================\n");
		std::print("Total elapsed time:    {:.4f} seconds\n", wallClockTime);
		std::print("Simulation time:       {:.4f} seconds\n", simulationTime);

		if (numSteps > 0) {
			double avgTimePerStep = simulationTime / numSteps;
			std::print("Average time per step: {:.6f} seconds ({:.2f} ms)\n", avgTimePerStep, avgTimePerStep * 1000.0);
		}

		std::print("Particles:             {}\n", numParticles);
		std::print("Simulation steps:      {}\n", numSteps);

		if (numParticles > 0 && numSteps > 0) {
			double interactionsPerSecond = (static_cast<double>(numParticles) * numParticles / 2.0 * numSteps) / simulationTime;
			std::print("Pairwise interactions: {:.2e} per second\n", interactionsPerSecond);
		}

		if (verbose) {
			std::print("\nNote: Cache hit/miss statistics require Windows Performance Analyzer (WPA)\n");
			std::print("or PAPI instrumentation for detailed L1-L3 cache vs main memory analysis.\n");
		}

		std::print("=====================================\n");
	}
	void Choice(const bool isSoa) {
		std::print("Data Layout: {}\n", isSoa ? "Structure of Arrays (SoA)" : "Array of Structures (AoS)");
	}
}