# In your workspace root (e.g., ~/ros2_ws)
colcon build --packages-select sllidar_ros2
source install/setup.bash 

Now you can use the `angle_filter_inverted` parameter in your launch file or with `ros2 param set`.

**Example 1: Exclude the front of the robot (0° to 90° and 270° to 360°)**

This means you want to *keep* only the back, from 90° to 270°.

```bash
# Launch command
ros2 launch sllidar_ros2 sllidar.launch.py angle_min_degrees:=90.0 angle_max_degrees:=270.0 angle_filter_inverted:=false

**Example 2: Keep only the front of the robot (remove the back 90° to 270°)**

Here, you set the range you want to *remove* and set `inverted` to `true`.

```bash
# Dynamic command while running
ros2 param set /sllidar_node_filter angle_min_degrees 90.0
ros2 param set /sllidar_node_filter angle_max_degrees 270.0
ros2 param set /sllidar_node_filter angle_filter_inverted true

**Example 3: Keep a wrap-around range (e.g., 315° to 45°)**

Set `min` greater than `max` and keep `inverted` as `false`.

```bash
# Dynamic command while running
ros2 param set /sllidar_node_filter angle_min_degrees 315.0
ros2 param set /sllidar_node_filter angle_max_degrees 45.0
ros2 param set /sllidar_node_filter angle_filter_inverted false