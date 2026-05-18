import yaml
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch.launch_context import LaunchContext
from launch_ros.actions import Node

def launch_setup(context: LaunchContext):
    """
    This function is executed at launch time and generates the list of nodes
    to launch based on the YAML configuration file.
    """
    # Get the path to the config file that was declared as a launch argument
    lidar_config_file = LaunchConfiguration('lidar_config_file').perform(context)

    # Load the YAML file
    with open(lidar_config_file, 'r') as file:
        config = yaml.safe_load(file)
        if 'lidar_configs' not in config:
            raise Exception("'lidar_configs' not found in the YAML file")
        lidar_configs = config['lidar_configs']

    # Create a list to hold all the Node actions
    lidar_nodes = []

    # Loop through the configurations and create a Node for each LiDAR
    for lidar_config in lidar_configs:
        
        # Define parameters for the node from the config file
        params = [
            {'udp_ip': lidar_config['udp_ip']},
            {'udp_port': lidar_config['udp_port']},
            {'frame_id': lidar_config['frame_id']},
            {'angle_min_degrees': lidar_config['angle_min_degrees']},
            {'angle_max_degrees': lidar_config['angle_max_degrees']},
            {'angle_filter_inverted': lidar_config['angle_filter_inverted']},
            {'inverted': lidar_config.get('inverted', False)},
            {'scan_mode': lidar_config.get('scan_mode', 'Sensitivity')},
            {'channel_type': 'udp'},
        ]

        # Create the Node action
        node = Node(
            package='sllidar_ros2',
            executable='sllidar_node_filter',
            name=lidar_config['node_name'],
            parameters=params,
            output='screen',
            remappings=[
                ('scan', lidar_config['topic_name'])
            ]
        )
        lidar_nodes.append(node)

    return lidar_nodes

def generate_launch_description():
    config_root = LaunchConfiguration('config_root')

    # Declare the launch argument for the config file path
    config_root_arg = DeclareLaunchArgument(
        'config_root',
        default_value='/home/adata/ros2_amr50/service/config/AMR50',
        description='External config root path'
    )

    config_file_arg = DeclareLaunchArgument(
        'lidar_config_file',
        default_value=PathJoinSubstitution([config_root, 'lidar', 'lidar.yaml']),
        description='Path to the YAML file containing LiDAR configurations.'
    )

    # OpaqueFunction will call the launch_setup function at execution time
    # This ensures the LaunchConfiguration has a value before we try to use it.
    nodes_from_config = OpaqueFunction(function=launch_setup)

    # Return a LaunchDescription with the argument and the OpaqueFunction
    return LaunchDescription([
        config_root_arg,
        config_file_arg,
        nodes_from_config
    ])
