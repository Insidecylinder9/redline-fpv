# RedLine FPV build log

## 2.1 · La Rotonde, refined

This release began with a repeatable flight through the roundhouse. Replaying the same 1,200 camera poses showed where the rails met the apron, where the sunlight obscured detail and where objects had no visible support. The film comparison uses simulated inputs, a 750 g five-inch quad, a 6° camera mount and a 103° field of view.

- The geometry check kept 817,114 of 824,310 turntable triangles. It removed 188 detached groups and recovered seven groups that were within 3 mm of a supporting surface.
- The hall received new mountings, bracing, weathering, rail shoes, worn steel, exterior freight, numbered columns and a revised roof. The flight collision mesh has 1,503,802 opaque triangles.
- A physical RadioMaster Pocket in USB Joystick mode supplied measured stick directions, centers and endpoints. We checked startup at idle and the control bars. A second transmitter can require a different mapping.
- A pause menu adds a quit confirmation, calibration feedback, daylight and graphics settings. Free flight remains untimed.

[Read the geometry cleanup](../refine/clean.py) · [See the flight solver](../native/v2.1/Source/RedLineFPV/FlightCore.h) · [Inspect the control mapping](../native/v2.1/Source/RedLineFPV/RotorRadio.cpp)

## 2.0 · La Rotonde

A scan of a railway turntable gave the simulator real close-range detail. The surrounding workshop was reconstructed from photographs and heritage records. The flight core tests contacts against the opaque scene triangles, including the pit below the deck. See the [scan credits](../native/v2.0/CREDITS.txt) for sources and adaptation notes.

## 1.0 · Five locations

The offline browser and Windows editions introduced five locations, USB calibration, three aircraft sizes and instant recovery. The Packard Plant environment uses 2017 public-domain height data from Detroit. [How Packard was built](packard.md)

## What we still want to measure

- Compare logged stick and gyro inputs from a known five-inch setup against the simulation. Report mass, tilt and rates with each comparison.
- Test response time and frame pacing on more hardware.
- Improve close views of damaged steel, remaining baked lighting in the scan and repeated sections of the outer hall.

The footage demonstrates a simulator. A rendered frame rate is not a hardware benchmark. Source validation and repeatable test paths are useful for finding regressions. They do not establish that the simulated aircraft is identical to any physical quad.
