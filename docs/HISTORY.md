# RedLine FPV build log

## 6.0.0 · Three-site public playtest

V6 adds Meridian Garage and Corvid Point, the 835 g five-inch setup, a radio-first launch screen, button-driven menus, and short-shutter motion blur. The one-site [V5 pilot](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v5.0.1) remains available alongside earlier milestones.

## 3.0 · La Rotonde and the industrial yard

The dome now opens onto a 158 m radius practice area. Four additional launch points bring the total to eight. Fly under or through the transfer bridge, dive the three-storey shaft, pass between the boiler stacks or return through the west gantry.

- The dome and its scanned turntable remain at the center. The surrounding workshops, rail stock, industrial props and 17 original weathered graffiti designs are fictional additions.
- The yard warning gives you up to three seconds to turn back within a 5 m buffer. At 400 ft above the yard the simulator stops upward movement while preserving lateral flight and descent.
- The collision mesh contains 1,650,004 faces. The five-inch quad cleared all 54 tested paths at both Precision and Agile rates with God mode off. [Simulated clearance results](Flight-checks.csv)
- V3 calibration checks used recorded RadioMaster Pocket endpoints and simulated inputs. We have yet to measure live radio latency on this build.

[Player guide](PLAY.md) · [Practice notes](PRACTICE.md) · [Level source](../flight30/README.md)

### 2.2 · Development work incorporated into V3

V3 includes the following changes from the internal 2.2 build.

- New radio setup is mandatory. Each axis must have valid travel, both endpoints and a separate channel. The final step checks idle throttle and centered sticks.
- Restored the earlier fixed drag as the starting feel alongside an intermediate curve and the existing rotor-based curve. Added persistent physics, field of view and motion blur settings.
- Rebuilt the ragged apron, service walks and booth trim. Refined all 47 scan texture tiles, the camera lens, roof, sidings, exterior and daylight.
- Replaced invisible flight limits with early warnings and a return to a recent safe position. Ground contact and untimed practice remain available.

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
