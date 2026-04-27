#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <vector>

// =====================================================================
// [編譯期注入黑魔法]
// 目的：在不修改原始碼的前提下，讓 SLlidarNode 的建構子能接收 NodeOptions。
// =====================================================================
static rclcpp::NodeOptions g_test_options;
#define Node(name) Node(name, g_test_options)

// --- 包含原始碼 ---
#define main main_disabled
#include "../../src/sllidar_node_filter.cpp"
#undef main
#undef Node

// 引入合法私有存取引擎
#include "../include/access_private.hpp"

// =====================================================================
// 宣告我們要偷取的私有目標
// =====================================================================
DECLARE_PRIVATE_MEMBER_ACCESSOR(AngleMinTag, SLlidarNode, double, angle_min_)
DECLARE_PRIVATE_MEMBER_ACCESSOR(AngleMaxTag, SLlidarNode, double, angle_max_)
DECLARE_PRIVATE_MEMBER_ACCESSOR(AngleFilterInvertedTag, SLlidarNode, bool, angle_filter_inverted_)
DECLARE_PRIVATE_METHOD_ACCESSOR(OnParamEventTag, SLlidarNode, rcl_interfaces::msg::SetParametersResult, (const std::vector<rclcpp::Parameter>&), on_parameter_event)

class SLLidarFilterLogicTest : public ::testing::Test {
protected:
    void SetUp() override {
        g_test_options = rclcpp::NodeOptions();
        rclcpp::init(0, nullptr);
        node = std::make_shared<SLlidarNode>();
    }

    void TearDown() override {
        node.reset();
        rclcpp::shutdown();
    }

    // Helper function to extract angle, matching SLlidarNode::getAngle
    static float getAngle(const sl_lidar_response_measurement_node_hq_t& n) {
        return n.angle_z_q14 * 90.f / 16384.f;
    }

    /**
     * @brief 模擬 sllidar_node_filter.cpp 中的過濾邏輯
     * @return 經過濾後應保留的節點
     */
    std::vector<sl_lidar_response_measurement_node_hq_t> apply_filter(
        const std::vector<sl_lidar_response_measurement_node_hq_t>& input_nodes) 
    {
        auto min_ptr = Accessor<AngleMinTag>::ptr;
        auto max_ptr = Accessor<AngleMaxTag>::ptr;
        auto inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;

        double angle_min_ = node.get()->*min_ptr;
        double angle_max_ = node.get()->*max_ptr;
        bool angle_filter_inverted_ = node.get()->*inv_ptr;

        std::vector<sl_lidar_response_measurement_node_hq_t> final_nodes;
        bool is_wrap_around = (angle_min_ > angle_max_);
        const double eps = 1e-6;

        if (is_wrap_around) {
            std::vector<sl_lidar_response_measurement_node_hq_t> part1, part2;
            for (const auto& n : input_nodes) {
                float angle_rad = DEG2RAD(getAngle(n));
                bool in_range = (angle_rad >= angle_min_ - eps || angle_rad <= angle_max_ + eps);
                if (in_range != angle_filter_inverted_) {
                    if (angle_rad >= angle_min_ - eps) part2.push_back(n);
                    else part1.push_back(n);
                }
            }
            final_nodes.insert(final_nodes.end(), part2.begin(), part2.end());
            final_nodes.insert(final_nodes.end(), part1.begin(), part1.end());
        } else {
            for (const auto& n : input_nodes) {
                float angle_rad = DEG2RAD(getAngle(n));
                bool in_range = (angle_rad >= angle_min_ - eps && angle_rad <= angle_max_ + eps);
                if (in_range != angle_filter_inverted_) {
                    final_nodes.push_back(n);
                }
            }
        }
        return final_nodes;
    }

    /**
     * @brief 建立模擬雷達數據點 (360點，每度一點)
     */
    std::vector<sl_lidar_response_measurement_node_hq_t> create_mock_scan() {
        std::vector<sl_lidar_response_measurement_node_hq_t> nodes(360);
        for (int i = 0; i < 360; ++i) {
            nodes[i].angle_z_q14 = (sl_u16)(i * 16384 / 90);
            nodes[i].dist_mm_q2 = 1000 * 4; // 1.0m
            nodes[i].quality = 30 << 2;
        }
        return nodes;
    }

    std::shared_ptr<SLlidarNode> node;
};

/**
 * @brief 標準順向區間過濾 (90-180度)
 */
TEST_F(SLLidarFilterLogicTest, StandardFiltering_90_180) {
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;

    node.get()->*min_ptr = DEG2RAD(90.0);
    node.get()->*max_ptr = DEG2RAD(180.0);
    node.get()->*inv_ptr = false;

    auto input = create_mock_scan();
    auto output = apply_filter(input);

    // 預期應包含 90 到 180 度的點 (共約 91 點)
    EXPECT_FALSE(output.empty());
    for (const auto& n : output) {
        float angle = getAngle(n);
        EXPECT_GE(angle, 90.0 - 0.1);
        EXPECT_LE(angle, 180.0 + 0.1);
    }
}

/**
 * @brief 標準順向區間反轉過濾
 */
TEST_F(SLLidarFilterLogicTest, StandardFilteringInverted_90_180) {
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;

    node.get()->*min_ptr = DEG2RAD(90.0);
    node.get()->*max_ptr = DEG2RAD(180.0);
    node.get()->*inv_ptr = true;

    auto input = create_mock_scan();
    auto output = apply_filter(input);

    // 預期不應包含 90-180 度的點
    for (const auto& n : output) {
        float angle = getAngle(n);
        bool in_forbidden_range = (angle > 90.1 && angle < 179.9);
        EXPECT_FALSE(in_forbidden_range) << "Error: Point at " << angle << " should have been filtered out";
    }
}

/**
 * @brief 環繞區間過濾 (300-60度)
 * 強制性要求：驗證跨越 0 度線的邏輯。
 */
TEST_F(SLLidarFilterLogicTest, WraparoundFiltering_300_60) {
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;

    node.get()->*min_ptr = DEG2RAD(300.0);
    node.get()->*max_ptr = DEG2RAD(60.0);
    node.get()->*inv_ptr = false;

    auto input = create_mock_scan();
    auto output = apply_filter(input);

    EXPECT_FALSE(output.empty());
    for (const auto& n : output) {
        float angle = getAngle(n);
        // 應在 [300, 360) 或 [0, 60]
        bool valid = (angle >= 300.0 - 0.1 || angle <= 60.0 + 0.1);
        EXPECT_TRUE(valid) << "Error: Point at " << angle << " is outside the wrap-around range [300, 60]";
    }
}

/**
 * @brief 環繞區間反轉過濾
 */
TEST_F(SLLidarFilterLogicTest, WraparoundFilteringInverted_300_60) {
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;

    node.get()->*min_ptr = DEG2RAD(300.0);
    node.get()->*max_ptr = DEG2RAD(60.0);
    node.get()->*inv_ptr = true;

    auto input = create_mock_scan();
    auto output = apply_filter(input);

    for (const auto& n : output) {
        float angle = getAngle(n);
        // 應在 (60, 300)
        EXPECT_GT(angle, 60.0 - 0.1);
        EXPECT_LT(angle, 300.0 + 0.1);
    }
}

/**
 * @brief 執行中動態縮小過濾範圍
 * 在節點運行過程中，透過 ROS 2 參數服務動態修改過濾範圍，並驗證其是否立即生效。
 */
TEST_F(SLLidarFilterLogicTest, DynamicReconfigureRange) {
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;
    auto on_param_event_ptr = Accessor<OnParamEventTag>::ptr;

    auto input = create_mock_scan();
    
    // 初始狀態：全範圍過濾 (0-360)
    node.get()->*min_ptr = DEG2RAD(0.0);
    node.get()->*max_ptr = DEG2RAD(360.0);
    node.get()->*inv_ptr = false;

    // 驗證初始全範圍
    auto initial_output = apply_filter(input);
    EXPECT_EQ(initial_output.size(), 360) << "Error: Initial output should be full range";

    // 動態縮小過濾範圍：angle_max_degrees 設為 90.0
    std::vector<rclcpp::Parameter> params_set_max;
    params_set_max.emplace_back("angle_max_degrees", 90.0);
    (node.get()->*on_param_event_ptr)(params_set_max); // 模擬參數服務調用

    // 驗證新的過濾範圍
    auto filtered_output = apply_filter(input);
    EXPECT_FALSE(filtered_output.empty());
    for (const auto& n : filtered_output) {
        float angle = getAngle(n);
        EXPECT_GE(angle, 0.0 - 0.1);
        EXPECT_LE(angle, 90.0 + 0.1);
    }
    EXPECT_LT(filtered_output.size(), 360) << "Error: Filtered output size should be less than full range";
}

/**
 * @brief 執行中動態反轉過濾邏輯
 * 在節點運行過程中，動態改變 `angle_filter_inverted` 參數。
 */
TEST_F(SLLidarFilterLogicTest, DynamicReconfigureInversion) {
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;
    auto on_param_event_ptr = Accessor<OnParamEventTag>::ptr;

    auto input = create_mock_scan();

    // 初始狀態：過濾範圍 [0, 90]，不反轉 (保留 [0, 90])
    node.get()->*min_ptr = DEG2RAD(0.0);
    node.get()->*max_ptr = DEG2RAD(90.0);
    node.get()->*inv_ptr = false;
    
    auto initial_output = apply_filter(input);
    EXPECT_FALSE(initial_output.empty());
    for (const auto& n : initial_output) {
        float angle = getAngle(n);
        EXPECT_GE(angle, 0.0 - 0.1);
        EXPECT_LE(angle, 90.0 + 0.1);
    }
    EXPECT_LT(initial_output.size(), 360) << "Error: Initial output should be filtered to [0, 90]";


    // 動態反轉過濾邏輯：angle_filter_inverted 設為 true
    std::vector<rclcpp::Parameter> params_set_inverted;
    params_set_inverted.emplace_back("angle_filter_inverted", true);
    (node.get()->*on_param_event_ptr)(params_set_inverted); // 模擬參數服務調用

    // 驗證反轉後的過濾範圍 (應保留 (90, 360))
    auto inverted_output = apply_filter(input);
    EXPECT_FALSE(inverted_output.empty());
    for (const auto& n : inverted_output) {
        float angle = getAngle(n);
        EXPECT_GT(angle, 90.0 + 0.1);
        EXPECT_LT(angle, 360.0 - 0.1);
    }
    EXPECT_LT(inverted_output.size(), 360) << "Error: Inverted output size should be filtered to (90, 360)";
    EXPECT_NE(initial_output.size(), inverted_output.size()) << "Error: Output size should change after inversion";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
