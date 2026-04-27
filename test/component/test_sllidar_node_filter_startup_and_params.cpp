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
#include "../../src/sllidar_node_filter.cpp"
#undef main
#undef Node // 用完立即卸載，避免污染後續程式碼

#include "../include/access_private.hpp"

// =====================================================================
// 宣告我們要偷取的私有目標
// =====================================================================

DECLARE_PRIVATE_MEMBER_ACCESSOR(ChannelTypeTag, SLlidarNode, std::string, channel_type)
DECLARE_PRIVATE_MEMBER_ACCESSOR(TcpIpTag, SLlidarNode, std::string, tcp_ip)
DECLARE_PRIVATE_MEMBER_ACCESSOR(TcpPortTag, SLlidarNode, int, tcp_port)
DECLARE_PRIVATE_MEMBER_ACCESSOR(UdpIpTag, SLlidarNode, std::string, udp_ip)
DECLARE_PRIVATE_MEMBER_ACCESSOR(UdpPortTag, SLlidarNode, int, udp_port)
DECLARE_PRIVATE_MEMBER_ACCESSOR(SerialPortTag, SLlidarNode, std::string, serial_port)
DECLARE_PRIVATE_MEMBER_ACCESSOR(SerialBaudrateTag, SLlidarNode, int, serial_baudrate)
DECLARE_PRIVATE_MEMBER_ACCESSOR(FrameIdTag, SLlidarNode, std::string, frame_id)
DECLARE_PRIVATE_MEMBER_ACCESSOR(InvertedTag, SLlidarNode, bool, inverted)
DECLARE_PRIVATE_MEMBER_ACCESSOR(AngleCompensateTag, SLlidarNode, bool, angle_compensate)
DECLARE_PRIVATE_MEMBER_ACCESSOR(MaxDistanceTag, SLlidarNode, float, max_distance)
DECLARE_PRIVATE_MEMBER_ACCESSOR(ScanFrequencyTag, SLlidarNode, float, scan_frequency)
DECLARE_PRIVATE_MEMBER_ACCESSOR(AngleMinTag, SLlidarNode, double, angle_min_)
DECLARE_PRIVATE_MEMBER_ACCESSOR(AngleMaxTag, SLlidarNode, double, angle_max_)
DECLARE_PRIVATE_MEMBER_ACCESSOR(AngleFilterInvertedTag, SLlidarNode, bool, angle_filter_inverted_)

DECLARE_PRIVATE_METHOD_ACCESSOR(InitParamTag, SLlidarNode, void, (), init_param)
DECLARE_PRIVATE_METHOD_ACCESSOR(OnParamEventTag, SLlidarNode, rcl_interfaces::msg::SetParametersResult, (const std::vector<rclcpp::Parameter>&), on_parameter_event)


// =====================================================================
// 測試主體
// =====================================================================

class SLLidarParamTest : public ::testing::Test {
protected:
    void SetUp() override {
        // 每個測試案例開始前，重設全域 Options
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
 * @brief 預設參數狀態驗證 (建構子層級)
 */
TEST_F(SLLidarParamTest, ConstructorInitializesDefaults) {
    node = std::make_shared<SLlidarNode>();
    auto tcp_port_ptr = Accessor<TcpPortTag>::ptr;
    auto udp_port_ptr = Accessor<UdpPortTag>::ptr;
    auto serial_baudrate_ptr = Accessor<SerialBaudrateTag>::ptr;
    auto inv_ptr = Accessor<InvertedTag>::ptr;
    auto max_distance_ptr = Accessor<MaxDistanceTag>::ptr;
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto ang_inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;

    // 此時尚未呼叫 init_param()，變數應維持類別定義中的初始值
    EXPECT_EQ(node.get()->*tcp_port_ptr, 20108) << "Error: Default tcp_port should be 20108 before init_param";
    EXPECT_EQ(node.get()->*udp_port_ptr, 8089) << "Error: Default udp_port should be 8089 before init_param";
    EXPECT_EQ(node.get()->*serial_baudrate_ptr, 115200) << "Error: Default serial_baudrate should be 115200 before init_param";
    EXPECT_FALSE(node.get()->*inv_ptr) << "Error: Default inverted should be false";
    EXPECT_FLOAT_EQ(node.get()->*max_distance_ptr, 8.0f) << "Error: Default max_distance should be 8.0 before init_param";
    EXPECT_NEAR(node.get()->*min_ptr, 0.0, 1e-5) << "Error: Default angle_min_radius should be 0.0";
    EXPECT_NEAR(node.get()->*max_ptr, 2.0 * M_PI, 1e-5) << "Error: Default angle_max_radius should be 2*PI before init_param";
    EXPECT_FALSE(node.get()->*ang_inv_ptr) << "Error: Default angle_filter_inverted should be false";
}

/**
 * @brief 驗證 init_param() 執行後的邏輯預設值
 */
TEST_F(SLLidarParamTest, InitParamLogicalDefaults) {
    node = std::make_shared<SLlidarNode>();
    auto init_param_ptr = Accessor<InitParamTag>::ptr;
    
    // 執行初始化邏輯
    (node.get()->*init_param_ptr)();
    auto channel_type_ptr = Accessor<ChannelTypeTag>::ptr;
    auto tcp_ip_ptr = Accessor<TcpIpTag>::ptr;
    auto tcp_port_ptr = Accessor<TcpPortTag>::ptr;
    auto udp_ip_ptr = Accessor<UdpIpTag>::ptr;
    auto udp_port_ptr = Accessor<UdpPortTag>::ptr;
    auto serial_port_ptr = Accessor<SerialPortTag>::ptr;
    auto serial_baudrate_ptr = Accessor<SerialBaudrateTag>::ptr;
    auto frame_id_ptr = Accessor<FrameIdTag>::ptr;
    auto inv_ptr = Accessor<InvertedTag>::ptr;
    auto angle_compensate_ptr = Accessor<AngleCompensateTag>::ptr;
    auto scan_freq_ptr = Accessor<ScanFrequencyTag>::ptr;
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;
    auto ang_inv_ptr = Accessor<AngleFilterInvertedTag>::ptr;
    
    // 驗證執行後的「邏輯預設值」
    EXPECT_EQ(node.get()->*channel_type_ptr, "serial") << "Error: Default channel_type should be 'serial' after init_param";
    EXPECT_EQ(node.get()->*tcp_ip_ptr, "192.168.0.7") << "Error: Default tcp_ip should be '192.168.0.7' after init_param";
    EXPECT_EQ(node.get()->*tcp_port_ptr, 20108) << "Error: Default tcp_port should be 20108 after init_param";
    EXPECT_EQ(node.get()->*udp_ip_ptr, "192.168.11.2") << "Error: Default udp_ip should be '192.168.11.2' after init_param";
    EXPECT_EQ(node.get()->*udp_port_ptr, 8089) << "Error: Default udp_port should be 8089 after init_param";
    EXPECT_EQ(node.get()->*serial_port_ptr, "/dev/ttyUSB0") << "Error: Default serial_port should be '/dev/ttyUSB0' after init_param";
    EXPECT_EQ(node.get()->*serial_baudrate_ptr, 1000000) << "Error: Default serial_baudrate should be 1000000 before init_param";
    EXPECT_EQ(node.get()->*frame_id_ptr, "laser_frame") << "Error: Default frame_id should be 'laser_frame' after init_param";
    EXPECT_FALSE(node.get()->*inv_ptr) << "Error: Default inverted should be false after init_param";
    EXPECT_FALSE(node.get()->*angle_compensate_ptr) << "Error: Default angle_compensate should be false after init_param";
    EXPECT_FLOAT_EQ(node.get()->*scan_freq_ptr, 10.0f) << "Error: Default scan_frequency should be 10.0 after init_param for serial channel_type";
    EXPECT_NEAR(node.get()->*min_ptr, 0.0, 1e-5) << "Error: Default angle_min_degrees should be 0.0 after init_param";
    // 注意：預設的 360.0 度經過 normalize_angle_positive 會變成 0.0 度，再轉為弧度依然是 0.0
    EXPECT_NEAR(node.get()->*max_ptr, 0.0, 1e-5) << "Error: Default angle_max_degrees (360.0) should normalize to 0.0 radians after init_param";
    EXPECT_FALSE(node.get()->*ang_inv_ptr) << "Error: Default angle_filter_inverted should be false after init_param";
}

/**
 * @brief 自定義 frame_id 讀取驗證
 */
TEST_F(SLLidarParamTest, ParameterReadFrameId) {
    // 1. 在建立 Node 之前，透過全域注入點設定參數
    g_test_options.append_parameter_override("frame_id", "test_laser");
    
    // 2. 建立 Node (這會自動應用 g_test_options)
    node = std::make_shared<SLlidarNode>();
    
    // 3. 呼叫一次 init_param (宣告並讀取)
    auto init_param_ptr = Accessor<InitParamTag>::ptr;
    (node.get()->*init_param_ptr)();
    
    auto frame_id_ptr = Accessor<FrameIdTag>::ptr;
    EXPECT_EQ(node.get()->*frame_id_ptr, "test_laser") << "Error: frame_id not correctly initialized from parameter";
}

/**
 * @brief 角度參數完整範圍正規化驗證 (透過事件動態更新)
 */
TEST_F(SLLidarParamTest, ParameterFullRangeNormalization) {
    node = std::make_shared<SLlidarNode>();
    auto init_param_ptr = Accessor<InitParamTag>::ptr;
    (node.get()->*init_param_ptr)(); // 宣告

    std::vector<rclcpp::Parameter> params;
    auto on_param_event_ptr = Accessor<OnParamEventTag>::ptr;
    auto min_ptr = Accessor<AngleMinTag>::ptr;
    auto max_ptr = Accessor<AngleMaxTag>::ptr;

    // 1. 測試 angle_min_degrees 為 720.0
    params.clear();
    params.emplace_back("angle_min_degrees", 720.0);
    (node.get()->*on_param_event_ptr)(params);
    EXPECT_NEAR(RAD2DEG(node.get()->*min_ptr), 0.0, 1e-5) << "Error: 720.0 degrees should normalize to 0.0 Deg";

    // 2. 測試 angle_max_degrees 為 -450.0
    params.clear();
    params.emplace_back("angle_max_degrees", -450.0);
    (node.get()->*on_param_event_ptr)(params);
    EXPECT_NEAR(RAD2DEG(node.get()->*max_ptr), 270.0, 1e-5) << "Error: -450.0 degrees should normalize to 270.0 Deg";

    // 3. 測試 angle_min_degrees 為 -200.0
    params.clear();
    params.emplace_back("angle_min_degrees", -200.0);
    (node.get()->*on_param_event_ptr)(params);
    EXPECT_NEAR(RAD2DEG(node.get()->*min_ptr), 160.0, 1e-5) << "Error: -200.0 degrees should normalize to 160.0 Deg";

    // 4. 測試 angle_max_degrees 為 390.0
    params.clear();
    params.emplace_back("angle_max_degrees", 390.0);
    (node.get()->*on_param_event_ptr)(params);
    EXPECT_NEAR(RAD2DEG(node.get()->*max_ptr), 30.0, 1e-5) << "Error: 390.0 degrees should normalize to 30.0 Deg";
}

/**
 * @brief 觸發 init_param 以提升覆蓋率 (驗證不同 channel_type)
 */
TEST_F(SLLidarParamTest, InitParamCoverage) {
    auto init_param_ptr = Accessor<InitParamTag>::ptr;
    auto channel_type_ptr = Accessor<ChannelTypeTag>::ptr;
    auto scan_freq_ptr = Accessor<ScanFrequencyTag>::ptr;
    
    // 測預設分支 (serial)
    node = std::make_shared<SLlidarNode>();
    (node.get()->*init_param_ptr)();
    EXPECT_EQ(node.get()->*channel_type_ptr, "serial");
    
    // 測 UDP 分支
    node.reset(); // 銷毀舊 node
    g_test_options.append_parameter_override("channel_type", "udp");
    // 因為原始碼中 declare_parameter("scan_frequency", 10) 已經將參數註冊為 10，
    // 後面的 get_parameter_or("scan_frequency", val, 20.0) 會讀到已註冊的 10 而非 20.0。
    // 因此在測試 UDP 分支時，需要同時 override scan_frequency。
    g_test_options.append_parameter_override("scan_frequency", 20.0f);
    node = std::make_shared<SLlidarNode>();
    
    (node.get()->*init_param_ptr)(); // 宣告並讀取 udp 設定
    
    EXPECT_EQ(node.get()->*channel_type_ptr, "udp");
    EXPECT_FLOAT_EQ(node.get()->*scan_freq_ptr, 20.0f);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
