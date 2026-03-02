# UniverseNN: Memory Layout Discovery

While preforming some bench marks for UniverseNN, I decided to run an experiemnet to showcase what the benefit would be when performing some computation on a Struct of Array (SoA) versus usinging an Array of Struct (AoS).

When using a relatviely small number of steps n=1,000 and number of particlces m=100 we can still still see a nearly 20% increase in effieceny for SoA in comapriosn to AoS.

This is because when we are using SOA we are only ever bringing in data that is actually releveant to the calculations.

When we do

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

it may look so much cleaner thatn doing someting like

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

However, we must always rememebr that we are writing code not only for the other programmers but also the machine running them.

CPU's communicate in terms of cache lines and we do not get the level of isolation in the AoS approach as we do the SoA apprahc because more data is polluting the cache line then is relevant.

While intuitevly it may be appealing to load in a struct and perform the calculation there, if not all the data is relevant why bring it in?

Alwasy try to remind yourself and your emotional support pickles.

Data Oriented programming is not about making code look cleaner for the human who reads it; but rather its about making it easier for the machine that runs it to execute it.
