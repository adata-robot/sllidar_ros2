#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>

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
DECLARE_PRIVATE_METHOD_ACCESSOR(CheckHealthTag, SLlidarNode, bool, (ILidarDriver*), checkSLLIDARHealth)
DECLARE_PRIVATE_METHOD_ACCESSOR(GetDeviceInfoTag, SLlidarNode, bool, (ILidarDriver*), getSLLIDARDeviceInfo)

// 引入共用的 Mock 驅動程式
#include "../include/mock_node_driver.hpp"

using namespace sl;

class SLLidarNodeFilterHealthTest : public ::testing::Test {
protected:
    void SetUp() override {
        rclcpp::init(0, nullptr);
        node = std::make_shared<SLlidarNode>();
        mock_drv = new MockNodeDriver(); 
        
        auto drv_ptr = Accessor<DrvTag>::ptr;
        node.get()->*drv_ptr = mock_drv;
    }

    void TearDown() override {
        // node->drv 在 解構時會被 delete，所以這裡不需要手動 delete mock_drv
        rclcpp::shutdown();
    }

    std::shared_ptr<SLlidarNode> node;
    MockNodeDriver* mock_drv;
};

// 驗證硬體狀態正常時的處理邏輯
TEST_F(SLLidarNodeFilterHealthTest, CheckHealthStatusOk) {
    this->mock_drv->health_status = SL_LIDAR_STATUS_OK;
    auto check_health_ptr = Accessor<CheckHealthTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_TRUE((this->node.get()->*check_health_ptr)(this->node.get()->*drv_ptr));
}

// 驗證硬體狀態為警告時的處理邏輯 (警告不應中斷節點)
TEST_F(SLLidarNodeFilterHealthTest, CheckHealthStatusWarning) {
    this->mock_drv->health_status = SL_LIDAR_STATUS_WARNING;
    auto check_health_ptr = Accessor<CheckHealthTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_TRUE((this->node.get()->*check_health_ptr)(this->node.get()->*drv_ptr));
}

// 驗證硬體狀態為錯誤時的處理邏輯 (錯誤應標記不健康)
TEST_F(SLLidarNodeFilterHealthTest, CheckHealthStatusError) {
    this->mock_drv->health_status = SL_LIDAR_STATUS_ERROR;
    auto check_health_ptr = Accessor<CheckHealthTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_FALSE((this->node.get()->*check_health_ptr)(this->node.get()->*drv_ptr));
}

// 驗證硬體狀態為未知時的處理邏輯
TEST_F(SLLidarNodeFilterHealthTest, CheckHealthStatusUnknown) {
    this->mock_drv->health_status = 99; // Unknown status
    auto check_health_ptr = Accessor<CheckHealthTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_FALSE((this->node.get()->*check_health_ptr)(this->node.get()->*drv_ptr));
}

// 驗證與硬體通訊超時或失敗時的處理邏輯
TEST_F(SLLidarNodeFilterHealthTest, CheckHealthCommError) {
    this->mock_drv->health_op_result = SL_RESULT_OPERATION_TIMEOUT;
    auto check_health_ptr = Accessor<CheckHealthTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_FALSE((this->node.get()->*check_health_ptr)(this->node.get()->*drv_ptr));
}

// 驗證成功取得設備資訊並解析的邏輯
TEST_F(SLLidarNodeFilterHealthTest, GetDeviceInfoSuccess) {
    auto get_info_ptr = Accessor<GetDeviceInfoTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_TRUE((this->node.get()->*get_info_ptr)(this->node.get()->*drv_ptr));
}

// 驗證取得設備資訊時發生通訊超時的錯誤處理
TEST_F(SLLidarNodeFilterHealthTest, GetDeviceInfoTimeout) {
    this->mock_drv->info_op_result = SL_RESULT_OPERATION_TIMEOUT;
    auto get_info_ptr = Accessor<GetDeviceInfoTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_FALSE((this->node.get()->*get_info_ptr)(this->node.get()->*drv_ptr));
}

// 驗證取得設備資訊時發生一般通訊錯誤的處理 
TEST_F(SLLidarNodeFilterHealthTest, GetDeviceInfoOtherError) {
    this->mock_drv->info_op_result = SL_RESULT_OPERATION_FAIL;
    auto get_info_ptr = Accessor<GetDeviceInfoTag>::ptr;
    auto drv_ptr = Accessor<DrvTag>::ptr;
    EXPECT_FALSE((this->node.get()->*get_info_ptr)(this->node.get()->*drv_ptr));
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
