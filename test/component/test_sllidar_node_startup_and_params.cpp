#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>

// =====================================================================
// [編譯期注入黑魔法]
// 目的：在不修改原始碼的前提下，讓 SLlidarNode 的建構子能接收 NodeOptions。
// 原理：替換 SLlidarNode 建構子中對父類別 Node(name) 的呼叫。
// =====================================================================
static rclcpp::NodeOptions g_test_options;
#define Node(name) Node(name, g_test_options)

// --- 包含原始碼 ---
#define main main_disabled
#include "../../src/sllidar_node.cpp"
#undef main
#undef Node // 用完立即卸載，避免污染後續程式碼

#include "../include/access_private.hpp"

// =====================================================================
// 宣告我們要偷取的私有目標
// =====================================================================
DECLARE_PRIVATE_MEMBER_ACCESSOR(ChannelTypeTag, SLlidarNode, std::string, channel_type)
DECLARE_PRIVATE_MEMBER_ACCESSOR(SerialPortTag, SLlidarNode, std::string, serial_port)
DECLARE_PRIVATE_MEMBER_ACCESSOR(FrameIdTag, SLlidarNode, std::string, frame_id)

DECLARE_PRIVATE_METHOD_ACCESSOR(InitParamTag, SLlidarNode, void, (), init_param)

// =====================================================================
// 測試主體
// =====================================================================

class SLLidarParamSmokeTest : public ::testing::Test {
protected:
    void SetUp() override {
        g_test_options = rclcpp::NodeOptions();
        rclcpp::init(0, nullptr);
    }

    void TearDown() override {
        node.reset();
        rclcpp::shutdown();
    }

    std::shared_ptr<SLlidarNode> node;
};

/**
 * @brief 冒煙測試：驗證建構子與初始化後的預設參數
 * 深入的參數覆蓋率與異常路徑測試已移至 sllidar_node_filter 進行高強度測試。
 */
TEST_F(SLLidarParamSmokeTest, BasicParameterDefaultsSmokeTest) {
    node = std::make_shared<SLlidarNode>();
    auto init_param_ptr = Accessor<InitParamTag>::ptr;
    
    // 執行初始化
    (node.get()->*init_param_ptr)();
    
    auto channel_type_ptr = Accessor<ChannelTypeTag>::ptr;
    auto serial_port_ptr = Accessor<SerialPortTag>::ptr;
    auto frame_id_ptr = Accessor<FrameIdTag>::ptr;
    
    // 僅驗證最核心的預設介面值
    EXPECT_EQ(node.get()->*channel_type_ptr, "serial");
    EXPECT_EQ(node.get()->*serial_port_ptr, "/dev/ttyUSB0");
    EXPECT_EQ(node.get()->*frame_id_ptr, "laser_frame");
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
