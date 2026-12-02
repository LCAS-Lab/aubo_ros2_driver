# M1 — ARM64 Build and Physical Feedback Qualification

Date: 2026-12-02

## Platform

- NVIDIA Jetson AGX Orin 64 GB
- Ubuntu 22.04.5 LTS
- Linux 5.15.185-tegra
- ROS 2 Humble
- Docker 29.2.1
- AUBO i10 physical robot
- Upstream baseline: b502443
- AUBO SDK: 0.27.0-rc.4 ARM64
- SDK interface version: 0.26.0
- Server interface version: 0.24.0

## Build Results

- All seven ROS 2 packages built successfully.
- Gazebo and warehouse_ros_mongo excluded.
- SDK and ROS 2 libraries verified as ARM64 ELF binaries.
- No missing dynamic library dependencies detected.
- SDK download timed out on the campus network.
- Download succeeded using a mobile hotspot.
- Exact network failure cause remains unconfirmed.

## Runtime Results

| Configuration | Rate | Period Std. Dev. |
|---|---:|---:|
| Fake hardware | 199.988 Hz | 0.030 ms |
| Physical hardware | 200.000 Hz | 0.150 ms |

These are ROS 2 topic reception measurements,
not direct RTDE arrival-rate measurements.

## Physical Joint Positions (degrees)

- J1: -90.001
- J2: -15.003
- J3: 100.017
- J4: 24.999
- J5: 89.997
- J6: 0.002

## Legacy API Compatibility

Unsupported RPC methods:

- getHandguideFreeAxes
- getHandguideFeature

Unsupported RTDE field:

- R1_handle_dev_state

A temporary diagnostic patch removed the unsupported
RTDE field and its corresponding parser operation.

Hardware configuration and physical feedback succeeded
after this modification.

## Qualification Boundaries

- Hardware lifecycle remained inactive.
- Only joint_state_broadcaster was activated.
- No physical motion controller was activated.
- Physical motion control has not been qualified.
- The compatibility patch is diagnostic only.
- FIFO real-time scheduling remains disabled.
- Teach pendant touchscreen issue remains unresolved.

## Next Milestone

M2 — Legacy API Compatibility and Motion Qualification

1. Review unsupported API semantics.
2. Implement permanent compatibility handling.
3. Verify fake hardware trajectory tracking.
4. Verify physical safety functions.
5. Qualify servo activation and position hold.
6. Qualify supervised single-joint motion.
7. Benchmark cyclic control performance.
