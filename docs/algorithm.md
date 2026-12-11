# Calibration and maze algorithm

1. Place the robot on a safe stand with wheels clear. Connect USB and open Calibration.
2. Start calibration and sweep every sensor across the line and background for five seconds.
3. Watch each normalized reading cross the threshold. Reverse the physical surface or adapt signal polarity if readings are inverted.
4. Set low base PWM (for example 80), test motor direction briefly, then tune Kp with Ki/Kd at zero. Add Kd if it oscillates.
5. Test straight, curve and individual junctions before a complete maze. Adjust turn delay in the sketch for the actual robot.

The controller computes a weighted sensor centroid, subtracts the line center, and uses PID to change left/right PWM. Integral is clamped. With no detected line, it briefly rotates toward the last known side; after 1.5 seconds it faults and stops. In exploration mode, a sustained dead end becomes a U-turn. At a junction the chosen hand rule selects left or right when available. A sustained full-width marker is treated as the finish. `L B L → S` and related three-turn patterns reduce route length using angle arithmetic. Replay consumes stored choices at detected junctions.

This simple representation is suitable for tested line-maze layouts with repeatable junctions. It does not model arbitrary cyclic graphs or guarantee shortest paths. A physical maze may need intersection timing, encoders or graph mapping for reliable solving.
