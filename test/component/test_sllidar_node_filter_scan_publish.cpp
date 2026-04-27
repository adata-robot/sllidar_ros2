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
#include "../../src/sllidar_node_filter.cpp"
#undef main
#undef Node

// 引入合法私有存取引擎
#include "../include/access_private.hpp"

// =====================================================================
// 宣告我們要偷取的私有目標
// =====================================================================
DECLARE_PRIVATE_MEMBER_ACCESSOR(ScanPubTag, SLlidarNode, rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr, scan_pub)
DECLARE_PRIVATE_METHOD_ACCESSOR(PublishScanTag, SLlidarNode, void, (rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr&, const std::vector<sl_lidar_response_measurement_node_hq_t>&, rclcpp::Time, double, bool, float, std::string), publish_scan)

using namespace sl;

class SLLidarPublishTest : public ::testing::Test {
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
        // 在每次呼叫前，確保 received_scan 是乾淨的，避免被上一個測試污染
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
 * @brief 驗證 Basic 訊息頭與欄位賦值正確性
 */
TEST_F(SLLidarPublishTest, PublishBasicFormatAndHeaders) {
    auto nodes = create_mock_nodes(10, 0.0f, 90.0f); // 0 to 90 degrees
    
    rclcpp::Time start_time = node->now();
    double scan_time = 0.1;
    bool inverted = false;
    float max_distance = 8.0f;
    std::string frame_id = "test_publish_frame";

    auto pub_scan_ptr = Accessor<PublishScanTag>::ptr;
    auto scan_pub_ptr = Accessor<ScanPubTag>::ptr;

    (node.get()->*pub_scan_ptr)(node.get()->*scan_pub_ptr, nodes, start_time, scan_time, inverted, max_distance, frame_id);
    spin_until_message_received();

    ASSERT_NE(received_scan, nullptr) << "Error: Did not receive published scan message";
    
    // 驗證 Header
    EXPECT_EQ(received_scan->header.frame_id, frame_id) << "Error: frame_id mismatch";
    EXPECT_EQ(received_scan->header.stamp, start_time) << "Error: timestamp mismatch";

    // 驗證數量與配置
    EXPECT_EQ(received_scan->ranges.size(), 10u) << "Error: ranges size mismatch";
    EXPECT_EQ(received_scan->intensities.size(), 10u) << "Error: intensities size mismatch";
    EXPECT_FLOAT_EQ(received_scan->scan_time, scan_time) << "Error: scan_time mismatch";
    EXPECT_FLOAT_EQ(received_scan->range_max, max_distance) << "Error: range_max mismatch";
    
    // 驗證角度轉換邏輯 (0 hw -> PI ros, 90 hw -> PI/2 ros)
    // 預期 angle_min 對應 max_angle_hw (90 deg) => PI - 90 deg = PI/2
    // 預期 angle_max 對應 min_angle_hw (0 deg) => PI - 0 deg = PI
    EXPECT_NEAR(received_scan->angle_min, M_PI / 2.0, 1e-3) << "Error: angle_min incorrectly calculated";
    EXPECT_NEAR(received_scan->angle_max, M_PI, 1e-3) << "Error: angle_max incorrectly calculated";
}

/**
 * @brief 驗證 Inverted 參數為 true 時的資料反轉邏輯
 */
TEST_F(SLLidarPublishTest, PublishInversionLogic) {
    auto nodes = create_mock_nodes(10, 0.0f, 90.0f);
    
    // 讓其中一點距離為 0，測試 infinity 轉換
    nodes[0].dist_mm_q2 = 0; // 第一點距離設為 0
    
    auto pub_scan_ptr = Accessor<PublishScanTag>::ptr;
    auto scan_pub_ptr = Accessor<ScanPubTag>::ptr;

    // inverted = true
    (node.get()->*pub_scan_ptr)(node.get()->*scan_pub_ptr, nodes, node->now(), 0.1, true, 8.0f, "test_frame");
    spin_until_message_received();
    
    ASSERT_NE(received_scan, nullptr);
    
    // 如果 inverted = true，程式裡的寫法是 index = i
    // 所以 ranges[0] 會對應到 nodes[0] (距離 0)，應被轉換為 infinity
    EXPECT_TRUE(std::isinf(received_scan->ranges[0])) << "Error: inverted logic failed to map 0-distance to infinity at index 0";
    EXPECT_FLOAT_EQ(received_scan->ranges[9], 1.0f) << "Error: inverted logic failed to map valid distance correctly";
}

/**
 * @brief 驗證 Inverted 參數為 false 時的資料正常 (反向) 邏輯
 */
TEST_F(SLLidarPublishTest, PublishNormalLogic) {
    auto nodes = create_mock_nodes(10, 0.0f, 90.0f);
    
    nodes[0].dist_mm_q2 = 0; 
    
    auto pub_scan_ptr = Accessor<PublishScanTag>::ptr;
    auto scan_pub_ptr = Accessor<ScanPubTag>::ptr;

    // inverted = false 
    (node.get()->*pub_scan_ptr)(node.get()->*scan_pub_ptr, nodes, node->now(), 0.1, false, 8.0f, "test_frame");
    spin_until_message_received();
    
    ASSERT_NE(received_scan, nullptr);
    
    // 如果 inverted = false，程式寫法是 index = N - 1 - i
    // 所以 ranges[9] 會對應到 nodes[0]，應被轉換為 infinity
    EXPECT_TRUE(std::isinf(received_scan->ranges[9])) << "Error: normal logic failed to map 0-distance to infinity at the end of the array";
    EXPECT_FLOAT_EQ(received_scan->ranges[0], 1.0f) << "Error: normal logic failed to map valid distance correctly";
}

/**
 * @brief 驗證傳入空資料時的防禦邏輯
 */
TEST_F(SLLidarPublishTest, PublishEmptyData) {
    // 1. Drain the queue (清空殘留訊息)
    // 讓 executor 跑幾次，把前一個測試可能留在 queue 裡面的訊息消化掉
    for (int i = 0; i < 5; ++i) {
        rclcpp::spin_some(node);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    received_scan = nullptr; // 確保清空

    std::vector<sl_lidar_response_measurement_node_hq_t> empty_nodes;
    
    auto pub_scan_ptr = Accessor<PublishScanTag>::ptr;
    auto scan_pub_ptr = Accessor<ScanPubTag>::ptr;

    // 2. 呼叫 publish_scan，傳入空資料
    (node.get()->*pub_scan_ptr)(node.get()->*scan_pub_ptr, empty_nodes, node->now(), 0.1, false, 8.0f, "test_frame");
    
    // 3. 固定等待一段時間，確認沒有訊息進來
    for (int i = 0; i < 20; ++i) {
        rclcpp::spin_some(node);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    
    // 預期不應收到任何訊息
    EXPECT_EQ(received_scan, nullptr) << "Error: Node published a message despite empty input data";
}

/**
 * @brief 觸發 publish_scan 內部的回繞邏輯 (angle_min > angle_max)
 */
TEST_F(SLLidarPublishTest, PublishWrapAroundLogic) {
    // 構造跨越 ROS 0 度的數據: 假設硬體掃描範圍是 350 度到 10 度
    // 這樣對應到 ROS 角度就會是 M_PI - 350*DEG2RAD 和 M_PI - 10*DEG2RAD
    // 這會導致 ROS angle_min > angle_max，從而觸發 -= 2 * M_PI 的邏輯
    auto nodes = create_mock_nodes(10, 350.0f, 370.0f); // 350 to 10 (370) degrees
    
    rclcpp::Time start_time = node->now();
    
    auto pub_scan_ptr = Accessor<PublishScanTag>::ptr;
    auto scan_pub_ptr = Accessor<ScanPubTag>::ptr;

    (node.get()->*pub_scan_ptr)(node.get()->*scan_pub_ptr, nodes, start_time, 0.1, false, 8.0f, "test_frame");
    spin_until_message_received();

    ASSERT_NE(received_scan, nullptr);
    
    // 預期 angle_min 已經減去 2*PI，所以會小於 angle_max
    EXPECT_LT(received_scan->angle_min, received_scan->angle_max) << "Error: Wrap-around logic failed to adjust angle_min";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
