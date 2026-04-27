#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <std_srvs/srv/empty.hpp>

// --- C++ 測試黑魔法處理 SOP ---
#define main main_disabled
#include "../../src/sllidar_node_filter.cpp"
#undef main

// 引入合法私有存取引擎
#include "../include/access_private.hpp"

// =====================================================================
// 宣告我們要偷取的私有目標
// =====================================================================
DECLARE_PRIVATE_MEMBER_ACCESSOR(DrvTag, SLlidarNode, ILidarDriver*, drv)
DECLARE_PRIVATE_METHOD_ACCESSOR(StopMotorTag, SLlidarNode, bool, (const std::shared_ptr<std_srvs::srv::Empty::Request>, std::shared_ptr<std_srvs::srv::Empty::Response>), stop_motor)
DECLARE_PRIVATE_METHOD_ACCESSOR(StartMotorTag, SLlidarNode, bool, (const std::shared_ptr<std_srvs::srv::Empty::Request>, std::shared_ptr<std_srvs::srv::Empty::Response>), start_motor)

// 引入共用的 Mock 驅動程式
#include "../include/mock_node_driver.hpp"

using namespace sl;

class SLLidarNodeFilterServiceTest : public ::testing::Test {
protected:
    void SetUp() override {
        rclcpp::init(0, nullptr);
        node = std::make_shared<SLlidarNode>();
        mock_drv = new MockNodeDriver();
        auto drv_ptr = Accessor<DrvTag>::ptr;
        node.get()->*drv_ptr = mock_drv; 
    }

    void TearDown() override {
        rclcpp::shutdown();
    }

    std::shared_ptr<SLlidarNode> node;
    MockNodeDriver* mock_drv;
};

TEST_F(SLLidarNodeFilterServiceTest, MotorControlStopServiceLogic) {
    auto request = std::make_shared<std_srvs::srv::Empty::Request>();
    auto response = std::make_shared<std_srvs::srv::Empty::Response>();

    auto stop_motor_ptr = Accessor<StopMotorTag>::ptr;
    bool result = (this->node.get()->*stop_motor_ptr)(request, response);

    EXPECT_TRUE(result);
    EXPECT_EQ(this->mock_drv->last_speed, 0);
}

TEST_F(SLLidarNodeFilterServiceTest, MotorControlStartServiceLogic) {
    auto request = std::make_shared<std_srvs::srv::Empty::Request>();
    auto response = std::make_shared<std_srvs::srv::Empty::Response>();

    auto start_motor_ptr = Accessor<StartMotorTag>::ptr;
    bool result = (this->node.get()->*start_motor_ptr)(request, response);

    EXPECT_TRUE(result);
    EXPECT_TRUE(this->mock_drv->start_scan_called);
}

TEST_F(SLLidarNodeFilterServiceTest, ServiceCallBeforeConnectFails) {
    this->mock_drv->is_connected_mock = false;

    auto request = std::make_shared<std_srvs::srv::Empty::Request>();
    auto response = std::make_shared<std_srvs::srv::Empty::Response>();

    auto start_motor_ptr = Accessor<StartMotorTag>::ptr;
    auto stop_motor_ptr = Accessor<StopMotorTag>::ptr;

    bool result_start = (this->node.get()->*start_motor_ptr)(request, response);
    EXPECT_FALSE(result_start);

    bool result_stop = (this->node.get()->*stop_motor_ptr)(request, response);
    EXPECT_TRUE(result_stop);
}

// 覆蓋 start_motor 內部的 setMotorSpeed 失敗分支
TEST_F(SLLidarNodeFilterServiceTest, StartMotorSetSpeedFails) {
    this->mock_drv->set_motor_speed_result = SL_RESULT_OPERATION_FAIL;

    auto request = std::make_shared<std_srvs::srv::Empty::Request>();
    auto response = std::make_shared<std_srvs::srv::Empty::Response>();

    auto start_motor_ptr = Accessor<StartMotorTag>::ptr;
    bool result = (this->node.get()->*start_motor_ptr)(request, response);
    
    // 如果 setMotorSpeed 失敗，start_motor 應該返回 false
    EXPECT_FALSE(result);
}

// 覆蓋 start_motor 內部的 startScan 失敗分支
TEST_F(SLLidarNodeFilterServiceTest, StartMotorStartScanFails) {
    this->mock_drv->start_scan_result = SL_RESULT_OPERATION_FAIL;

    auto request = std::make_shared<std_srvs::srv::Empty::Request>();
    auto response = std::make_shared<std_srvs::srv::Empty::Response>();

    auto start_motor_ptr = Accessor<StartMotorTag>::ptr;
    // 根據原本的程式碼邏輯，即使 startScan 失敗，最後還是回傳 true
    bool result = (this->node.get()->*start_motor_ptr)(request, response);
    
    EXPECT_TRUE(result);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
