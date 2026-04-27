#ifndef MOCK_NODE_DRIVER_HPP
#define MOCK_NODE_DRIVER_HPP

#include "sl_lidar.h"
#include <string>
#include <vector>
#include <algorithm> // for std::sort

using namespace sl;

/**
 * @brief 共用的 Mock 驅動程式，用於模擬 SLAMTEC Lidar 的硬體回報。
 * 可以在測試中動態修改 health_status 等變數來控制其行為。
 */
class MockNodeDriver : public ILidarDriver {
public:
    MockNodeDriver() 
        : health_status(SL_LIDAR_STATUS_OK), 
          health_op_result(SL_RESULT_OK), 
          info_op_result(SL_RESULT_OK),
          is_connected_mock(true),
          last_speed(-1),
          start_scan_called(false),
          set_motor_speed_result(SL_RESULT_OK),
          start_scan_result(SL_RESULT_OK),
          scan_loop_count(0) {}

    // --- 健康與設備資訊 ---
    sl_result getHealth(sl_lidar_response_device_health_t& health, sl_u32) override {
        health.status = health_status;
        health.error_code = 0;
        return health_op_result;
    }

    sl_result getDeviceInfo(sl_lidar_response_device_info_t& info, sl_u32) override {
        info.firmware_version = 0x0102; // 1.2
        info.hardware_version = 3;
        for(int i=0; i<16; i++) {
            info.serialnum[i] = (sl_u8)i;
        }
        return info_op_result;
    }

    // --- 連線狀態 ---
    bool isConnected() override { return is_connected_mock; }
    sl_result connect(IChannel*) override { return SL_RESULT_OK; }
    void disconnect() override {}

    // --- 馬達與掃描控制 (Services) ---
    sl_result setMotorSpeed(sl_u16 speed=0) override {
        last_speed = speed;
        return set_motor_speed_result;
    }

    sl_result startScan(bool, bool, sl_u32, LidarScanMode* out_scan_mode) override {
        start_scan_called = true;
        if (out_scan_mode) {
            out_scan_mode->max_distance = 8.0; // 8 meters
            out_scan_mode->us_per_sample = 100; // 10KHz sample rate
        }
        return start_scan_result;
    }

    // --- 數據抓取 ---
    sl_result grabScanDataHq(sl_lidar_response_measurement_node_hq_t* nodebuffer, size_t& count, sl_u32) override {
        if (scan_loop_count > 0) {
            count = 360; // 模擬一圈 360 個點
            for (size_t i = 0; i < count; ++i) {
                nodebuffer[i].angle_z_q14 = (sl_u16)(i * 16384 / 90); // Angle from 0 to 360
                nodebuffer[i].dist_mm_q2 = 1000 * 4; // 1.0m
                nodebuffer[i].quality = 30 << 2;
                nodebuffer[i].flag = 0;
            }
            scan_loop_count--;
            return SL_RESULT_OK;
        }
        return SL_RESULT_OPERATION_TIMEOUT; // 模擬掃描結束
    }
    
    sl_result ascendScanData(sl_lidar_response_measurement_node_hq_t* nodebuffer, size_t count) override {
        // 模擬 SDK 的排序邏輯
        std::sort(nodebuffer, nodebuffer + count, [](const sl_lidar_response_measurement_node_hq_t& a, const sl_lidar_response_measurement_node_hq_t& b) {
            return a.angle_z_q14 < b.angle_z_q14;
        });
        return SL_RESULT_OK;
    }

    // --- 其他必須實作的純虛擬函數 (Stubs) ---
    sl_result reset(sl_u32) override { return SL_RESULT_OK; }
    sl_result getAllSupportedScanModes(std::vector<LidarScanMode>&, sl_u32) override { return SL_RESULT_OK; }
    sl_result getTypicalScanMode(sl_u16&, sl_u32) override { return SL_RESULT_OK; }
    sl_result startScanExpress(bool, sl_u16, sl_u32, LidarScanMode*, sl_u32) override { return SL_RESULT_OK; }
    sl_result checkMotorCtrlSupport(MotorCtrlSupport&, sl_u32) override { return SL_RESULT_OK; }
    sl_result getFrequency(const LidarScanMode&, const sl_lidar_response_measurement_node_hq_t*, size_t, float&) override { return SL_RESULT_OK; }
    sl_result setLidarIpConf(const sl_lidar_ip_conf_t&, sl_u32) override { return SL_RESULT_OK; }
    sl_result getLidarIpConf(sl_lidar_ip_conf_t&, sl_u32) override { return SL_RESULT_OK; }
    sl_result getDeviceMacAddr(sl_u8*, sl_u32) override { return SL_RESULT_OK; }
    sl_result stop(sl_u32) override { return SL_RESULT_OK; }
    sl_result grabScanDataHqWithTimeStamp(sl_lidar_response_measurement_node_hq_t*, size_t&, sl_u64&, sl_u32) override { return SL_RESULT_OK; }
    sl_result getScanDataWithIntervalHq(sl_lidar_response_measurement_node_hq_t*, size_t&) override { return SL_RESULT_OK; }
    sl_result getMotorInfo(LidarMotorInfo&, sl_u32) override { return SL_RESULT_OK; }
    sl_result negotiateSerialBaudRate(sl_u32, sl_u32*) override { return SL_RESULT_OK; }
    LIDARTechnologyType getLIDARTechnologyType(const sl_lidar_response_device_info_t*) override { return LIDAR_TECHNOLOGY_TRIANGULATION; }
    LIDARMajorType getLIDARMajorType(const sl_lidar_response_device_info_t*) override { return LIDAR_MAJOR_TYPE_A_SERIES; }
    sl_result getModelNameDescriptionString(std::string& s, bool, const sl_lidar_response_device_info_t*, sl_u32) override { s="Mock"; return SL_RESULT_OK; }

    // --- 控制 Mock 行為與記錄狀態的變數 ---
    sl_u8 health_status;
    sl_result health_op_result;
    sl_result info_op_result;
    bool is_connected_mock;
    int last_speed;
    bool start_scan_called;
    int scan_loop_count; // 控制 grabScanDataHq 回傳數據的次數
    
    // 用於覆蓋錯誤分支
    sl_result set_motor_speed_result;
    sl_result start_scan_result;
};

#endif // MOCK_NODE_DRIVER_HPP
