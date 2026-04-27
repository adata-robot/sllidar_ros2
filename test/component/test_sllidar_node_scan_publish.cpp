#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <chrono>
#include <thread>
#include <cmath>

// =====================================================================
// [編譯期注入黑魔法]
// =====================================================================
static rclcpp::NodeOptions g_test_options;
#define Node(name) Node(name, g_test_options)

// --- C++ 測試黑魔法處理 SOP ---
#define main main_disabled
#include "../../src/sllidar_node.cpp"
#undef main
#undef Node

// 引入合法私有存取引擎
#include "../include/access_private.hpp"

// =====================================================================
// 宣告我們要偷取的私有目標
// =====================================================================
DECLARE_PRIVATE_MEMBER_ACCESSOR(ScanPubTag, SLlidarNode, rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr, scan_pub)
DECLARE_PRIVATE_METHOD_ACCESSOR(PublishScanTag, SLlidarNode, void, (rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr&, sl_lidar_response_measurement_node_hq_t*, size_t, rclcpp::Time, double, bool, float, float, float, std::string), publish_scan)


using namespace sl;

class SLLidarNodePublishTest : public ::testing::Test {
protected:
    void SetUp() override {
        g_test_options = rclcpp::NodeOptions();
        rclcpp::init(0, nullptr);
        node = std::make_shared<SLlidarNode>();

        // 建立訂閱者來接收測試用發布的資料
        received_scan = nullptr;
        sub = node->create_subscription<sensor_msgs::msg::LaserScan>(
            "scan", 
            rclcpp::QoS(10), 
            [this](sensor_msgs::msg::LaserScan::SharedPtr msg) {
                this->received_scan = msg;
            });
    }

    void TearDown() override {
        node.reset();
        sub.reset();
        rclcpp::shutdown();
    }

    std::vector<sl_lidar_response_measurement_node_hq_t> create_mock_nodes(int count, float start_angle, float end_angle) {
        std::vector<sl_lidar_response_measurement_node_hq_t> nodes(count);
        float angle_inc = (end_angle - start_angle) / (count - 1);
        for (int i = 0; i < count; ++i) {
            float angle = start_angle + i * angle_inc;
            nodes[i].angle_z_q14 = (sl_u16)(angle * 16384.0f / 90.0f); // 轉換為 q14 格式
            nodes[i].dist_mm_q2 = 1000 * 4; // 1000mm = 1.0m
            nodes[i].quality = 30 << 2;
        }
        return nodes;
    }

    void spin_until_message_received() {
        int timeout_ms = 1000;
        int elapsed_ms = 0;
        received_scan = nullptr;
        while (received_scan == nullptr && elapsed_ms < timeout_ms) {
            rclcpp::spin_some(node);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            elapsed_ms += 10;
        }
    }

    std::shared_ptr<SLlidarNode> node;
    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr sub;
    sensor_msgs::msg::LaserScan::SharedPtr received_scan;
};

/**
 * @brief 冒煙測試：驗證基礎發布邏輯與介面綁定
 * 複雜的角度補償、反轉邏輯與回繞邏輯已移至 sllidar_node_filter 進行高強度測試。
 */
TEST_F(SLLidarNodePublishTest, PublishBasicFormatSmokeTest) {
    auto nodes = create_mock_nodes(10, 0.0f, 90.0f); // 0 to 90 degrees

    rclcpp::Time start_time = node->now();
    double scan_time = 0.1;
    bool inverted = false;
    float max_distance = 8.0f;
    std::string frame_id = "smoke_test_frame";

    auto pub_scan_ptr = Accessor<PublishScanTag>::ptr;
    auto scan_pub_ptr = Accessor<ScanPubTag>::ptr;

    // 呼叫內部的 publish_scan 函數
    (node.get()->*pub_scan_ptr)(node.get()->*scan_pub_ptr, nodes.data(), nodes.size(), start_time, scan_time, inverted, 0.0f, M_PI/2.0f, max_distance, frame_id);
    spin_until_message_received();

    ASSERT_NE(received_scan, nullptr) << "Error: Smoke test failed - message not received";
    EXPECT_EQ(received_scan->header.frame_id, frame_id) << "Error: frame_id mismatch";;
    EXPECT_EQ(received_scan->ranges.size(), 10u) << "Error: ranges size mismatch";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
