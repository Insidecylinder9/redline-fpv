# La Rotonde V3 pilot notes

## Pick a line

Press **Tab** in the menu to cycle launch points. The original four are **Traverse**, **West bay**, **Apron** and **Cab side**. Try these four outside the dome.

| Launch point | First pass | Next challenge |
| --- | --- | --- |
| East bridge | Fly low beneath the transfer bridge and through the dome doorway. | Turn onto the upper walkway and line up both doorways. |
| West gantry | Fly down the loading lane through the support frames. | Enter the dome, turn around and reverse the line. |
| Boiler house | Aim between the brick stacks. | Drop into the service aisle and fly through the opening. |
| North shaft | Scout the open roof and identify the south doorway from outside. | Dive through the shaft, catch the descent near the floor and fly out the south door. |

Use **B** in flight to mark the start of your approach. **F** returns you there. **T** rewinds up to three seconds. With God mode off, **G** recovers you in place after a crash.

![The four outer launch areas around the roundhouse](images/yard30.jpg)

## Watch the limits

An amber cue appears as you approach the yard edge or ceiling. It appears earlier at higher approach speeds. The yard extends **158 m from the center** of the roundhouse. Outside that circle, the cue turns red even if the flight display is hidden. Turn back before three seconds pass or you reach 5 m beyond the edge. Either limit returns the quad level to a recent safe position.

The ceiling is **400 ft (121.92 m)** above the yard. It stops upward movement. You can still turn, move sideways and descend. Use the roof openings to dive back inside.

## A repeatable test on the sticks

Take the five-inch Bando Thrasher from West bay with Precision rates. Approach the cab and mark your line with **B**. Cut the throttle at a repeatable point. Press **Esc**, cycle **K** and resume. Use **F** to repeat from your marker. Physics changes stay selected through a rewind and across launches.

Changing **K** trades momentum for braking. Gravity, mass, tilt and stick curves stay the same. The default is Classic with a 110° field of view. **Left** and **Right** adjust the lens separately. The original 1.0 Windows build used Rotor Drag and 110°. To approximate the 2.1 setup select Rotor Drag, 103° and motion blur Off.

| Physics | Travel in one second | Exit speed | Braking distance |
| --- | ---: | ---: | ---: |
| Classic · earlier fixed drag | 9.43 m | 7.28 m/s | 6.96 m |
| Blended · equal parts fixed and motor-dependent | 10.31 m | 8.81 m/s | 7.23 m |
| Rotor Drag · 2.1 airborne model | 11.29 m | 10.65 m/s | 7.53 m |

The [native benchmark](../native/v3.0/Tests/handling.cpp) starts a 750 g quad at 12 m/s with level attitude and motors at hover. The travel test cuts throttle for one second. The separate braking test pitches the quad back 35° with enough thrust to balance its weight vertically. Results are simulated. The model runs at 480 Hz with 9.80665 m/s² gravity. The Blended curve is a tuning option. How a particular freestyle quad responds still needs flight log comparisons.

### USB input

A new controller enters a ten-position calibration. Multiple axes moving together, reversed endpoint errors, repeated assignments and invalid profiles block the corresponding step. The calibration supports reversed channels and asymmetric ranges. A valid final sample requires throttle below or equal to 6% and centered controls within 10%. The simulator pauses if the active radio disconnects. Check the meters again whenever you change transmitter models or channel settings.

### Motion at speed

**M** in the pause menu changes the camera shutter. Light is the default. Try Off if gap judgment matters most, then try Cinematic for a fluid camera pass. All three use the same geometry and preserve the center aiming reference.

| Setting | Unreal amount | Maximum streak width | Reference rate |
| --- | ---: | ---: | ---: |
| Off | 0 | 0 | — |
| Light | 0.24 | 0.8% of frame width | 60 fps |
| Cinematic | 0.48 | 1.9% of frame width | 60 fps |

The camera uses [Unreal motion vectors, a capped amount and a fixed reference rate](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-effects-in-unreal-engine#motionblur). Camera cuts suppress trails after a restart or return. The lens pass reduces peripheral softness, fringing and sharpening. Fine surface grain fades with distance to reduce shimmer.

[Liftoff’s graphics announcement](https://store.steampowered.com/news/posts/?appids=410340&enddate=1469622963&feed=steam_community_announcements) describes a switchable effect. [VelociDrone’s manual, page 12](https://www.velocidrone.com/downloads/VelociDroneManual.pdf#page=12) explains how stronger blur can make speed easier to perceive while making distance harder to judge. [Unity’s open-source post-processing reference](https://github.com/Unity-Technologies/PostProcessing/blob/v2/Documentation~/Motion-Blur.md) illustrates shutter control with depth and motion vectors. The settings in the table were chosen for RedLine FPV.

## How we checked the gaps

We used the [yard tests](../native/v3.0/Tests/yard.cpp) and [approach tests](../native/v3.0/Tests/approaches.cpp) to fly 54 lines twice, once with Precision rates and once with Agile. All 108 simulated passes cleared. We used the five-inch Bando Thrasher at 750 g, Classic drag and God mode off. The runs started in flight and used simulated stick commands. The shaft test started at 21 m and adjusted pitch and throttle during the dive and exit.

| Example line | Minimum clearance beyond the quad’s collision sphere |
| --- | ---: |
| Transfer bridge through both doors | 0.97 m |
| North factory dive and south exit | 1.80 m |
| Under the east bridge to the dome | 1.80 m |
| Boiler stacks to the aisle | 2.25 m |

[All flight checks (CSV)](Flight-checks.csv) include the closest point and the triangle it passed. Each run had to reach its destination with no collision and at least 5 cm of clearance beyond the 0.1843 m collision radius at each physics step. These figures describe the tested paths. Your clearance will depend on your approach, speed and stick inputs.

[Control tests](../native/v3.0/Tests/radio.cpp) replay recorded Pocket endpoint values and synthetic errors. [Boundary tests](../native/v3.0/Tests/zone.cpp) cover approach direction, the ceiling and return cases. [Collision checks](../native/v3.0/Tests/check.cpp) sample reference camera paths against the rebuilt mesh. These tests do not measure actual radio latency, frame rate on another PC or agreement with real flight logs.

Grigny scan by David SEVE (hbvr), adapted and relit under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). [Scan source and modifications](../native/v3.0/CREDITS.txt).
