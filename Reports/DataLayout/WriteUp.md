# UniverseNN: Memory Layout Discovery

I benchmarked UniverseNN using two memory layouts: Array of Structs (AoS) and Struct of Arrays (SoA).
Even at n = 10,000 and m = 100, SoA was ~20% faster.
At n = 100,000, it was still ~10% faster.

This is because when we are using SOA we are only ever bringing in data that is actually releveant to the calculations.

AoS layout

```cpp
  for (size_t i = 0; i < n; ++i) {
   for (size_t j = i + 1; j < n; ++j) {
    Model::Vector3D force = calculateGravitationalForce(
     bodies[i].position, bodies[j].position,
     bodies[i].mass, bodies[j].mass
    );
    forces[i] = forces[i] + force;
    forces[j] = forces[j] - force;
   }
  }
```

In an AoS layout, each bodies[i] likely contains position, velocity, mass, and possibly padding.

Modern CPUs fetch memory in 64-byte cache lines.
If we only need position and mass, velocity still comes along for the ride.

That increases cache pressure and wastes bandwidth.

SoA Layout

```cpp
  for (size_t i = 0; i < n; ++i) {
   for (size_t j = i + 1; j < n; ++j) {
    Model::Vector3D pos_i(coll.positionsX[i], coll.positionsY[i], coll.positionsZ[i]);
    Model::Vector3D pos_j(coll.positionsX[j], coll.positionsY[j], coll.positionsZ[j]);

    Model::Vector3D force = calculateGravitationalForce(
     pos_i, pos_j,
     coll.masses[i], coll.masses[j]
    );
    forceX[i] += force.x;
    forceY[i] += force.y;
    forceZ[i] += force.z;
    forceX[j] -= force.x;
    forceY[j] -= force.y;
    forceZ[j] -= force.z;
   }
  }
```

In the SoA, verison of the algorithm, data is packed contiguously, and homogeounsly.

This way we are getting better spatial locality, and loading in fewer irrelevent bytes into the cache line.

Alwasy try to remind yourself and your emotional support pickles.

Data Oriented programming is not about making code look cleaner for the human who reads it; but rather its about making it easier for the machine that runs it to execute it.
