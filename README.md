# ROS2 Navigation Implementation

This package implements autonomous navigation capabilities for the testbed robot using ROS2 Navigation Stack (Nav2). The implementation includes map loading, localization using AMCL, and navigation using various Nav2 plugins.

## System Architecture

The navigation system is implemented in three main components:

1. Map Loading
2. Localization
3. Navigation

### 1. Map Loading

- Copied map files from `testbed_bringup/maps` to `testbed_navigation/maps` for local access
- Uses `nav2_map_server` to load the provided map from `testbed_world.yaml`
- Map configuration includes:
  - Resolution: 0.05m/pixel
  - Origin coordinates
  - Occupancy thresholds

Launch command:
```bash
ros2 launch testbed_navigation map_loader.launch.py
```

### 2. Localization

Implements Adaptive Monte Carlo Localization (AMCL) for robot pose estimation:

- Particle filter configuration:
  - Particle range: 500-2000
  - Adaptive resampling
  - Motion model: Differential drive
- Sensor model:
  - Laser range: 0.1m - 12.0m
  - Likelihood field model
  - Beam count: 60

Launch command:
```bash
ros2 launch testbed_navigation localization.launch.py
```

### 3. Navigation

Implements full navigation stack using Nav2 plugins:

- Path Planning:
  - Global Planner: NavfnPlanner
  - Parameters optimized for efficiency
- Path Following:
  - Controller: RegulatedPurePursuitController
  - Optimized parameters for smooth motion
- Behavior Tree:
  - Recovery behaviors: Spin, Backup, Wait
  - Waypoint following capability
- Costmap Configuration:
  - Local costmap: 3m x 3m rolling window
  - Global costmap: Full map
  - Obstacle and inflation layers configured

Launch command:
```bash
ros2 launch testbed_navigation navigation.launch.py
```

## Usage Instructions

1. Start the full simulation:
```bash
ros2 launch testbed_bringup testbed_full_bringup.launch.py
```

2. Load the map:
```bash
ros2 launch testbed_navigation map_loader.launch.py
```

3. Start localization:
```bash
ros2 launch testbed_navigation localization.launch.py
```
   - Use Rviz's "2D Pose Estimate" tool to set initial pose

4. Launch navigation:
```bash
ros2 launch testbed_navigation navigation.launch.py
```
   - Use Rviz's "2D Goal Pose" tool to send navigation goals

## Configuration Files

- `/config/amcl_params.yaml`: AMCL configuration
- `/config/nav2_params.yaml`: Navigation stack configuration
- `/maps/testbed_world.yaml`: Map configuration

## Launch Files

- `map_loader.launch.py`: Launches map server with proper parameters
- `localization.launch.py`: Configures and launches AMCL
- `navigation.launch.py`: Sets up full navigation stack

## Dependencies

- ROS2 Humble
- Nav2 stack
- Gazebo (for simulation)

### Testing and Verification

The implementation has been tested with:
- Map loading verification in Rviz
- Successful localization using AMCL
- Navigation to multiple goals in the simulated environment
  
### Contact Info
- Name: Harshit Patro
- Contact No: 7735761538
- Mail_id:harshitpatro123@gmail.com
