# AUBO ROS 2 Driver — LCAS Lab

[Original Chinese README](README.zh-CN.md) | [Upstream AUBO repository](https://github.com/AuboRobot/aubo_ros2_driver) | [AUBO SDK API reference](https://docs.aubo-robotics.cn/arcs_api/en/index.html)

This repository is an LCAS Lab fork of the AUBO ROS 2 driver for robotic manipulation, motion planning, and control research. The initial upstream baseline is [`af101dad`](https://github.com/AuboRobot/aubo_ros2_driver/commit/af101dad9c83f5883f205ae451b07039d38d5bd0) (November 13, 2026).

The initial LCAS change is documentation only. The upstream driver, controllers, robot models, build scripts, and SDK dependencies are unchanged. This is not an SDK-free implementation.

## Status and scope

| Component | Upstream status | LCAS qualification |
| --- | --- | --- |
| Ubuntu 22.04 / ROS 2 Humble | Build and basic integration reported | Pending |
| Jetson AGX Orin / ARM64 | ES3 experiments reported | Pending for our AUBO i10 |
| Joint position control / MoveIt 2 | Implemented | Pending |
| Joint velocity control | Placeholder; no velocity command backend | Not supported |
| Fake hardware | Supported | Pending |
| Gazebo Classic | Excluded from documented Humble build | Not qualified |
| Hard real-time operation | Not guaranteed | Not qualified |

Upstream experiments and LCAS experiments are distinct. In particular, the ES3 results in the upstream documentation are not performance guarantees for an i10.

The separate [LCAS AUBO Interface](https://github.com/LCAS-Lab/lcas-aubo-interface) provides an independent Python RPC/RTDE reference for diagnostics and communication measurements. Do not allow two applications to issue motion commands to the same robot concurrently.

## Architecture

```mermaid
flowchart TD
    A["Research application / MoveIt 2"] --> B["ROS 2 trajectory controller"]
    B --> C["ros2_control hardware interface"]
    C --> D["AUBO C++ SDK: RPC + RTDE"]
    D <--> E["AUBO robot controller"]
    F["Dashboard client"] <-->|"WebSocket JSON-RPC, port 9012"| E
    G["Standalone command node"] --> H["AUBO C++ SDK"]
    H --> E
```

The main trajectory path uses the SDK's RPC and RTDE clients for position commands and feedback. The dashboard provides lifecycle services and a general JSON-RPC diagnostic service. The standalone command node is an **alternative** to the ros2_control motion path, not a concurrent motion controller.

| Package | Responsibility |
| --- | --- |
| `aubo_ros2_driver` | Hardware plugin, control launch, dashboard, standalone command node |
| `aubo_controllers` | AUBO trajectory controller, IO/status and freedrive controllers |
| `aubo_description` | URDF, Xacro, meshes and calibration tools (Git submodule) |
| `aubo_moveit_config` | MoveIt planning configuration |
| `aubo_msgs`, `aubo_dashboard_msgs` | ROS messages and services |
| `ros_joints_plan` | Joint trajectory planning example |
| `aubo_gazebo` | Gazebo Classic integration (not included in the documented Humble build) |

## 1. Installation and build

### Prerequisites

- Ubuntu 22.04, ROS 2 Humble, Git, Python 3, rosdep and colcon.
- Network access to GitHub, ROS package repositories and the AUBO SDK download host.
- A separate workspace is recommended to avoid conflicts with existing ROS installations.

The driver CMake configuration downloads AUBO C++ SDK `0.27.0-rc.4` for the host CPU architecture, unless a compatible pre-extracted SDK is supplied through `AUBO_SDK_ROOT`. It links against the manufacturer's binary library (`libaubo_sdk.so`, or the debug variant). ARM64 and x86_64 archives are not interchangeable.

**Review before building:** the upstream CMake configuration includes an automatic capability-configuration target, and real-hardware launch may invoke capability scripts again. Review the [CMake file](aubo_ros2_driver/CMakeLists.txt) and [scripts](aubo_ros2_driver/scripts) before building on a shared workstation. Do not install passwordless sudo rules or change system-wide linker configuration as a routine first step. Use an isolated development environment where practical.

### Clone and prepare

```bash
mkdir -p ~/ws_humble/src
cd ~/ws_humble/src
git clone https://github.com/LCAS-Lab/aubo_ros2_driver.git
cd ~/ws_humble
git -C src/aubo_ros2_driver submodule update --init --recursive
python3 src/aubo_ros2_driver/scripts/prepare_description.py
source /opt/ros/humble/setup.bash
```

The upstream model submodule is pinned to `47fa5e02fa873f27f7e812d31f31e3f4cf5e56b1`. The preparation script removes six dangling, unreferenced i10HL mesh symlinks when necessary. The submodule may show these local deletions and generated Xacro files; do not inadvertently commit or replace robot geometry.

### Resolve dependencies and build

After reviewing the build scripts and system changes, the upstream Humble procedure is:

```bash
# Run sudo rosdep init only if rosdep has not already been initialized.
rosdep update
rosdep install --from-paths src/aubo_ros2_driver --ignore-src -r -y --rosdistro humble \
  --skip-keys="gazebo_ros gazebo_ros2_control docker.io"

CMAKE_BUILD_PARALLEL_LEVEL=4 colcon build --base-paths src/aubo_ros2_driver \
  --packages-skip aubo_gazebo --parallel-workers 2 \
  --cmake-args -DCMAKE_BUILD_TYPE=Release
source install/setup.bash
```

This procedure omits Gazebo Classic and Docker test dependencies. Reduce build parallelism on memory-constrained systems. Use a consistent installation style; mixing ordinary installs and symlink installs can create conflicts.

Upstream reported seven packages built successfully on Humble. That result is not an LCAS build record. The [original README](README.zh-CN.md) retains the full dependency list and historical troubleshooting details.

## 2. Offline verification and visualization

Start with no physical robot connection. Inspect the available launch parameters and verify the model:

```bash
source /opt/ros/humble/setup.bash
source ~/ws_humble/install/setup.bash
ros2 launch aubo_ros2_driver aubo_control.launch.py --show-args
ros2 launch aubo_description aubo_viewer.launch.py
```

The upstream launch supports `use_fake_hardware:=true` using `mock_components/GenericSystem`, without connecting to the SDK for robot communication. For an i10 mock environment, first confirm the supported model identifier and launch arguments at the checked-out revision. Launch with fake hardware explicitly enabled; do not use a real robot IP during offline qualification.

The upstream mock action regression is available at:

```bash
cd ~/ws_humble
python3 src/aubo_ros2_driver/aubo_ros2_driver/test/check_mock_motion_actions.py
```

It uses an isolated ROS domain and mock GPIO to test pause and fault propagation. Run the applicable colcon tests after a successful build and record the results. Neither a successful mock test nor a loaded hardware plugin establishes physical motion safety.

## 3. Robot-specific kinematic calibration

The upstream calibration tool reads DH compensation data from the robot controller and produces a calibrated URDF:

`aubo_description/scripts/calibrate_urdf_dh.py`

The manufacturer documents NumPy and a matching Python SDK wheel (`pyaubo_sdk==0.27.1rc4`) as calibration dependencies, separate from the C++ SDK. Verify Python 3.10/ARM64 wheel availability before installation and avoid modifying unrelated Python environments.

A calibrated URDF belongs to one physical robot. Never reuse a calibration file from another arm, even of the same model. The generated file is placed under `aubo_description/urdf/<robot_model>_calibrated.urdf`. Rebuild the description package and use matching models in the driver and MoveIt with `use_calibrated:=true`. The default is false. See the original README for the calibration command, overwrite behavior and rebuild instructions.

LCAS must verify the model against physical joint feedback and measured TCP pose before relying on it for collision-aware motion planning.

<a id="控制频率与伺服周期"></a>

## 4. Control frequency and Servo configuration

| Parameter | Default | Meaning |
| --- | --- | --- |
| `controller_profile` | `auto` | Follow controller YAML for every robot model |
| `controller_profile:=es` | 100 Hz | Explicit ES profile |
| `controller_profile:=legacy` | 200 Hz | Explicit legacy profile |
| `controller_profile:=custom` | YAML | Custom configuration |
| `update_rate` | Unset | Override target controller-manager frequency (25–500 Hz) |
| `servo_period` | 0.01 s | Execution time `t` passed to servoJoint; `auto` pairs it with the target control period |
| `servo_mode` | 1 | Servo mode selection; actual support depends on controller and firmware |

A configured frequency is not a measured frequency. The upstream driver validates servo periods of 0.002–0.02 s and requires the control period to be less than five servo periods. Changing frequency or servo mode requires new timing and tracking qualification.

The documented RTDE configuration is 200 Hz for joint state and mode, and 50 Hz for extended TCP, IO and payload state. These subscription rates are independent of the controller-manager update rate.

The upstream control loop avoids repeated mode queries and queue-full busy retries, but synchronous SDK RPC and IO/configuration requests can still block. FIFO scheduling cannot eliminate network or controller-side delays. The approximate `5*t` session timeout/protection budget is not a safety-rated emergency stop or proof of tracking performance.

Use measured command intervals, RPC duration, return codes, feedback freshness, queue-full counts, overruns and tracking errors to evaluate a configuration. Upstream distinguishes a strict criterion (no overruns or queue-full events in the observation window) from a runtime criterion that permits limited transient events while requiring continued Servo operation, valid feedback and successful requested trajectories.

### Servo modes

| Mode | Upstream description |
| --- | --- |
| 0 | Exit Servo; internal use |
| 1 | Truncated planning Servo (default) |
| 2 | Direct passthrough |
| 3 | Buffered passthrough |
| 4 | SDK-defined 1 ms buffered passthrough |
| 5 | Planning Servo through all target points |
| 6 | Truncated planning Servo with ForceControl support |
| 7 | Planning Servo with ForceControl support |

The upstream real-robot records qualify mode 1 on the tested ES3. Other modes are not qualified by those records. Mode 4 does not establish stable 1 kHz ROS/RPC operation. Mode 1 may replace previous targets; mode 5 has different queue and waypoint semantics.

The supported motion command interface is **joint position**. The velocity interface is a placeholder; the upstream `speedServo()` backend does not send velocity commands.

### Upstream frequency evidence

The [ES cabinet acceptance report](aubo_ros2_driver/docs/es_cabinet.md) documents a wired AGX Orin-to-ES3 connection with an RK3568 / Forlinx OK3568-C controller. A short 110 Hz test (about 180 s, 19,819 calls, one queue-full event and one overrun) met the runtime criterion, but not the strict criterion. It included a single-wrist 0.005 rad round trip; higher-frequency trials encountered timing or queue problems.

These observations are limited to that cabinet, firmware and workload. They do not establish the i10's allowable command rate. Raw upstream logs were local artifacts, not included in the driver repository.

<a id="ros2_control-内核实时性配置"></a>

## 5. Real-time scheduling and system configuration

The controller manager attempts SCHED_FIFO priority 50. The upstream documentation describes two mechanisms: group/session limits and file capabilities for the control executable. Its capability scripts may also update the system linker cache because secure execution ignores LD_LIBRARY_PATH.

Use the least-privilege approach appropriate to the host. Review the scripts and their effects before applying them; avoid unrestricted passwordless sudo or global configuration changes. Verify the actual runtime scheduling policy rather than assuming a real-time kernel or elevated priority is sufficient. The original README documents the platform-specific setup and dynamic-library troubleshooting; LCAS has not qualified those changes on its Jetson.

## 6. Physical hardware integration — not yet LCAS-qualified

Real-hardware launch can activate controllers and enter Servo mode, even without a new user trajectory. Do not use the physical launch as a connectivity test.

Before any physical operation, confirm the robot identity, firmware and supported SDK API, accurate model and calibration, local safety status, payload/TCP configuration, workcell clearance, single command owner and available hardware emergency stop. A qualified operator must supervise commissioning. Begin with independent read-only state verification; validate the driver activation and recovery semantics before authorizing movement.

The upstream real-hardware entry points are `aubo_control.launch.py` and `aubo_moveit.launch.py`. Their model, robot IP, controller profile, Servo mode and calibration arguments must be set for the actual arm. Follow a separately reviewed hardware test procedure; the ES3 and i5 example targets in the original documentation are not i10 commissioning commands.

Once a reviewed driver is running, these are read-only ROS diagnostics:

```bash
ros2 param get /controller_manager update_rate
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /joint_states
```

<a id="碰撞或安全暂停后的-ros-恢复"></a>

### Safety pause, recovery and trajectory status

The upstream custom `aubo_controllers/AuboJointTrajectoryController` uses the hardware state interface `motion_status/execution_state` (0 ready, 1 paused, 2 latched fault) to propagate interruption to the FollowJointTrajectory action. A paused or failed trajectory must not be reported as successful.

The upstream November 2 ES3 experiment reports that an operator manually restored the robot to a motion-ready state after collision; with fresh feedback and no latched Servo fault, the active driver re-entered Servo and accepted a new goal. Old goals were not resumed. This behavior is not permission to bypass protective stops or automate recovery; a latched communication fault requires explicit recovery. Later implementation details should be checked against the source at the deployed revision.

## 7. Additional ROS interfaces

| Interface | Purpose |
| --- | --- |
| `/io_control/state` | IO status |
| `/robot_manage/state` | Freedrive/robot-management state |
| `/robot_config/state` | TCP offset and payload state |
| `/io_control/*` | IO and tool configuration services |
| `/robot_config/*` | Payload and TCP configuration services |
| `/robot_manage/*` | Robot lifecycle and handguide services |
| `/freedrive_mode_controller/enable_freedrive_mode` | Freedrive topic |
| `/jsonrpc_service` | Generic JSON-RPC debugging service |

The dashboard client connects to WebSocket port 9012 for robot lifecycle operations and JSON-RPC diagnostics. Its services can change hardware state; they are not emergency-stop interfaces. Normal IO and configuration requests should use their coordinated ROS interfaces instead of bypassing the motion path.

The standalone SDK-based `aubo_command.launch.py` exposes `/aubo/power_command`, `/aubo/joint_move`, `/aubo/linear_move` and `/aubo/command_status`. It executes one command at a time and reports accepted, running, succeeded, failed or rejected. Never run it as a second motion-command owner alongside ros2_control. Refer to the original README for message definitions, units and examples; do not replay example motion targets on an unqualified robot.

## 8. Troubleshooting

| Symptom | First check |
| --- | --- |
| Missing aubo_description | Initialize the model submodule and run the preparation script |
| Missing ROS packages | Source Humble and inspect rosdep output |
| SDK download or load failure | Check CPU architecture, archive version, network access and library dependencies |
| Symlink install failure | Inspect dangling model links; use a consistent install layout |
| FIFO warning | Review scheduling permissions and actual thread policy |
| Missing ROS typesupport libraries after file capabilities | Review secure-execution/linker-cache behavior before changing system configuration |
| Unstable Servo timing | Check RPC duration, call gaps, return codes, feedback age and controller workload; do not mask interruptions by increasing tolerances |

## 9. LCAS development roadmap

1. Preserve upstream baseline and provide English documentation.
2. Audit SDK, build dependencies and privileged scripts.
3. Qualify a reproducible Jetson ARM64 / Humble build.
4. Verify fake hardware, model, and fault propagation without a robot.
5. Establish supervised i10 state-feedback and motion qualification.
6. Compare communication latency and jitter with the independent LCAS Python interface.
7. Evaluate an SDK-independent C++ transport backend only if justified by evidence.

No LCAS real-hardware validation of this ROS 2 fork is claimed here.

## References and attribution

- [Original Chinese README (unchanged)](README.zh-CN.md)
- [Upstream Servo optimization record, 2026-10-29](aubo_ros2_driver/docs/servo_optimization_20261029.md)
- [Upstream ES controller compatibility record, 2026-10-29](aubo_ros2_driver/docs/es_controller_compatibility_20261029.md)
- [Upstream ES cabinet and frequency acceptance](aubo_ros2_driver/docs/es_cabinet.md)
- [AUBO SDK API reference](https://docs.aubo-robotics.cn/arcs_api/en/index.html)

The original driver is developed by AUBO and its contributors. LCAS Lab maintains this fork for research and evaluation. Existing source notices and third-party terms remain applicable; this documentation update does not grant additional rights to SDK binaries or robot models. Consult the upstream project and SDK terms before redistribution.
