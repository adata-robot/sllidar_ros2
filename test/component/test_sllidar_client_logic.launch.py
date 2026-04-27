import pytest
import unittest
import launch_testing.asserts
import rclpy
from launch import LaunchDescription
from launch_ros.actions import Node
from sensor_msgs.msg import LaserScan
import time
import threading

# 建立一個全域變數來儲存發布者節點，以便在測試中控制
test_scan_pub_node = None

@pytest.mark.launch_test
def generate_test_description():
    # 啟動被測客戶端節點 (移除會干擾的 prefix)
    sllidar_client_node = Node(
        package='sllidar_ros2',
        executable='sllidar_client',
        name='sllidar_client',
        output='screen'
    )

    return LaunchDescription([
        sllidar_client_node,
        launch_testing.actions.ReadyToTest(),
    ]), {
        'sllidar_client': sllidar_client_node,
    }

class TestSLLidarClient(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        rclpy.init()

    @classmethod
    def tearDownClass(cls):
        rclpy.shutdown()

    def test_client_receives_info(self):
        # 1. 啟動虛擬發布者
        node = rclpy.create_node('test_scan_pub')
        pub = node.create_publisher(LaserScan, 'scan', 10)
        
        # 2. 構造測試用訊息
        msg = LaserScan()
        msg.header.frame_id = "test_client_frame_999"
        msg.scan_time = 0.1
        msg.time_increment = 0.01 # 讓 count = 10
        msg.ranges = [1.0] * 10

        # 3. 發布幾次訊息確保對方收到
        for _ in range(5):
            msg.header.stamp = node.get_clock().now().to_msg()
            pub.publish(msg)
            time.sleep(0.2)
        
        # 4. 清理發布者
        node.destroy_node()

@launch_testing.post_shutdown_test()
class TestSLLidarClientAfterShutdown(unittest.TestCase):
    def test_exit_codes_and_output(self, proc_info, proc_output, sllidar_client):
        # 1. 驗證退出碼 (0 或被測試框架 SIGINT 的 -2)
        launch_testing.asserts.assertExitCodes(
            proc_info, 
            allowable_exit_codes=[0, -2], 
            process=sllidar_client
        )
        
        # 2. 驗證日誌輸出 (此時緩衝區已被清空，必定能查到)
        # 這裡不需要提供 process 參數，我們直接從全域輸出緩衝區查找
        launch_testing.asserts.assertInStdout(
            proc_output, 
            "I heard a laser scan test_client_frame_999", 
            process=sllidar_client
        )