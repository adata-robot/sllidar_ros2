#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <thread>
#include <chrono>

// 引入合法私有存取引擎 and mock driver
#include "../include/access_private.hpp"
#include "../include/mock_node_driver.hpp"

// --- Black magic to intercept driver creation ---
// This macro intercepts the call to createLidarDriver() within the included source file
// and returns a pointer to our global mock driver instance.
static sl::ILidarDriver* g_mock_driver_instance = nullptr;
#define createLidarDriver() (&g_mock_driver_instance)

// --- C++ 測試黑魔法處理 SOP ---
#define main main_disabled
#include "../../src/sllidar_node_filter.cpp"
#undef main
#undef createLidarDriver // Clean up macro after use

// =====================================================================
// 宣告我們要偷取的私有目標
// =====================================================================
DECLARE_PRIVATE_MEMBER_ACCESSOR(ScanPubTag, SLlidarNode, rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr, scan_pub)

class SLLidarWorkLoopTest : public ::testing::Test {
protected:
    void SetUp() override {
        rclcpp::init(0, nullptr);
        node = std::make_shared<SLlidarNode>();
        mock_drv = new MockNodeDriver();
        g_mock_driver_instance = mock_drv; // Set the global instance for the macro to use

        received_scan_count = 0;
        sub = node->create_subscription<sensor_msgs::msg::LaserScan>(
            "scan", 
            rclcpp::QoS(10), 
            [this](sensor_msgs::msg::LaserScan::SharedPtr msg) {
                (void)msg;
                this->received_scan_count++;
            });
    }

    void TearDown() override {
        node.reset();
        // The production code has a memory leak on the normal exit path of work_loop.
        // The driver is not deleted. So, we must manually delete our mock driver here.
        if (g_mock_driver_instance) {
            delete g_mock_driver_instance;
            g_mock_driver_instance = nullptr;
        }
        mock_drv = nullptr;
        rclcpp::shutdown();
    }

    std::shared_ptr<SLlidarNode> node;
    MockNodeDriver* mock_drv;
    int received_scan_count;
    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr sub;
};

/**
 * @brief 驗證 work_loop 是否能成功抓取、處理並發布掃描數據
 */
TEST_F(SLLidarWorkLoopTest, WorkLoopProcessesAndPublishes) {
    // 讓 work_loop 跑 3 圈
    mock_drv->scan_loop_count = 3;

    // 在另一個線程中運行 work_loop，因為它是一個阻塞循環
    std::thread work_loop_thread([this]() {
        node->work_loop();
    });

    // 等待足夠長的時間讓 work_loop 處理完所有數據
    int wait_cycles = 0;
    while(received_scan_count < 3 && wait_cycles < 100) { // Timeout after 1s
        rclcpp::spin_some(node);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        wait_cycles++;
    }
    
    // 手動觸發 need_exit 來停止 work_loop
    need_exit = true;
    work_loop_thread.join();
    need_exit = false; // Reset for other tests

    // 驗證是否收到了 3 次掃描數據
    EXPECT_EQ(received_scan_count, 3) << "Error: Did not receive the expected number of scans";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
