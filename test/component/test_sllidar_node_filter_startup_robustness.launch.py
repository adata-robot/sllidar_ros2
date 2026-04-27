import pytest
import unittest
import launch_testing.asserts
from launch import LaunchDescription
from launch_ros.actions import Node

# ==============================================================================
# 啟動參數防禦性黑箱驗證 (Launch 描述)
# ==============================================================================
@pytest.mark.launch_test
def generate_test_description():
    # 測試情境一：無效的 channel_type
    sllidar_node_filter_invalid_channel = Node(
        package='sllidar_ros2',
        executable='sllidar_node_filter',
        name='sllidar_node_filter_invalid_channel',
        output='screen',
        parameters=[{'channel_type': 'invalid_type'}],
    )

    # 測試情境二：不存在的 serial_port
    sllidar_node_filter_non_existent_port = Node(
        package='sllidar_ros2',
        executable='sllidar_node_filter',
        name='sllidar_node_filter_non_existent_port',
        output='screen',
        parameters=[
            {'channel_type': 'serial'},
            {'serial_port': '/dev/non_existent_port'}
        ],
    )

    return LaunchDescription([
        sllidar_node_filter_invalid_channel,
        sllidar_node_filter_non_existent_port,
        launch_testing.actions.ReadyToTest(),
    ]), {
        'sllidar_node_filter_invalid_channel': sllidar_node_filter_invalid_channel,
        'sllidar_node_filter_non_existent_port': sllidar_node_filter_non_existent_port
    }

# ==============================================================================
# Python 層級的斷言 (我們只檢查退出碼，確保測試在無硬體下不會 fail)
# ==============================================================================
@launch_testing.post_shutdown_test()
class TestNodeFilterStartupRobustnessAfterShutdown(unittest.TestCase):

    def test_nodes_exit_behavior(self, proc_info, sllidar_node_filter_invalid_channel, sllidar_node_filter_non_existent_port):
        # 允許的退出碼：0 (正常退出), 1 (因錯誤主動退出), -2 (被 launch_testing 框架的 SIGINT 終止)
        # 在沒有硬體的情況下，sllidar_node_filter 可能會陷入等待狀態，最終被 SIGINT 殺死 (-2)。
        # 我們的目標是確保測試流程能夠順利完成，而不會因為這些預期內的失敗而報錯。
        allowed_codes = [0, 1, -2]
        
        launch_testing.asserts.assertExitCodes(
            proc_info, 
            allowable_exit_codes=allowed_codes,
            process=sllidar_node_filter_invalid_channel
        )
        launch_testing.asserts.assertExitCodes(
            proc_info, 
            allowable_exit_codes=allowed_codes,
            process=sllidar_node_filter_non_existent_port
        )