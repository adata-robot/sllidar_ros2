#!/usr/bin/env python3

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node

def generate_launch_description():
    # Lidar Connection Parameters
    channel_type = LaunchConfiguration('channel_type', default='udp')
    udp_ip = LaunchConfiguration('udp_ip', default='192.168.11.2')
    udp_port = LaunchConfiguration('udp_port', default='8089') 
    
    # Lidar Configuration Parameters
    frame_id = LaunchConfiguration('frame_id', default='laser')
    inverted = LaunchConfiguration('inverted', default='false')
    angle_compensate = LaunchConfiguration('angle_compensate', default='false') # Note: Filter works best when this is false
    scan_mode = LaunchConfiguration('scan_mode', default='Sensitivity')
    
    # Dynamic Angle Clipping Parameters
    angle_min_degrees = LaunchConfiguration('angle_min_degrees', default='0.0')
    angle_max_degrees = LaunchConfiguration('angle_max_degrees', default='359.0')


    return LaunchDescription([
        DeclareLaunchArgument('channel_type', default_value=channel_type),
        DeclareLaunchArgument('udp_ip', default_value=udp_ip),
        DeclareLaunchArgument('udp_port', default_value=udp_port),
        DeclareLaunchArgument('frame_id', default_value=frame_id),
        DeclareLaunchArgument('inverted', default_value=inverted),
        DeclareLaunchArgument('angle_compensate', default_value=angle_compensate),
        DeclareLaunchArgument('scan_mode', default_value=scan_mode),
        
        # Declare the launch arguments for the angle filter
        DeclareLaunchArgument(
            'angle_min_degrees',
            default_value=angle_min_degrees,
            description='The minimum angle for the laser scan filter (degrees).'),
            
        DeclareLaunchArgument(
            'angle_max_degrees',
            default_value=angle_max_degrees,
            description='The maximum angle for the laser scan filter (degrees).'),

        Node(
            package='sllidar_ros2',
            executable='sllidar_node_filter',
            name='sllidar_node',
            parameters=[{
                'channel_type': channel_type, 
                'udp_ip': udp_ip,
                'udp_port': udp_port,
                'frame_id': frame_id,
                'inverted': inverted, 
                'angle_compensate': angle_compensate, 
                'scan_mode': scan_mode,
                # Pass the angle filter parameters to the node
                'angle_min_degrees': angle_min_degrees,
                'angle_max_degrees': angle_max_degrees,
            }],
            output='screen'),
    ])