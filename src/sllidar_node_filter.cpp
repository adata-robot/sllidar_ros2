/*
 * SLLIDAR ROS2 NODE (Modified with Advanced Dynamic Angle Clipping)
 *
 * Copyright (c) 2009 - 2014 RoboPeak Team
 * http://www.robopeak.com
 * Copyright (c) 2014 - 2022 Shanghai Slamtec Co., Ltd.
 * http://www.slamtec.com
 *
 */

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/laser_scan.hpp>
#include <std_srvs/srv/empty.hpp>
#include "sl_lidar.h"
#include "math.h"

#include <signal.h>
#include <vector>
#include <cmath> // For fmod
#include <algorithm> // For std::swap
#include <chrono>

#ifndef _countof
#define _countof(_Array) (int)(sizeof(_Array) / sizeof(_Array[0]))
#endif

#define DEG2RAD(x) ((x)*M_PI/180.)
#define RAD2DEG(x) ((x)*180./M_PI)


#define ROS2VERSION "1.0.1"

using namespace sl;

bool need_exit = false;

// Helper function to normalize any angle to the [0, 360) range
double normalize_angle_positive(double angle_deg) {
    return fmod(fmod(angle_deg, 360.0) + 360.0, 360.0);
}

class SLlidarNode : public rclcpp::Node
{
  public:
    SLlidarNode()
    : Node("sllidar_node_filter")
    {
      scan_pub = this->create_publisher<sensor_msgs::msg::LaserScan>("scan", rclcpp::QoS(rclcpp::KeepLast(10)));
      
      param_callback_handle_ = this->add_on_set_parameters_callback(
          std::bind(&SLlidarNode::on_parameter_event, this, std::placeholders::_1));
    }

  private:    
    rcl_interfaces::msg::SetParametersResult on_parameter_event(const std::vector<rclcpp::Parameter> &parameters)
    {
        rcl_interfaces::msg::SetParametersResult result;
        result.successful = true;

        for (const auto &param : parameters)
        {
            if (param.get_name() == "angle_min_degrees") {
                double user_min_deg = param.as_double();
                double internal_min_deg = normalize_angle_positive(user_min_deg);
                RCLCPP_INFO(this->get_logger(), "Updating angle_min_degrees to: %.2f (internal: %.2f)", user_min_deg, internal_min_deg);
                angle_min_ = DEG2RAD(internal_min_deg);

            } else if (param.get_name() == "angle_max_degrees") {
                double user_max_deg = param.as_double();
                double internal_max_deg = normalize_angle_positive(user_max_deg);
                RCLCPP_INFO(this->get_logger(), "Updating angle_max_degrees to: %.2f (internal: %.2f)", user_max_deg, internal_max_deg);
                angle_max_ = DEG2RAD(internal_max_deg);

            } else if (param.get_name() == "angle_filter_inverted") {
                RCLCPP_INFO(this->get_logger(), "Updating angle_filter_inverted to: %s", param.as_bool() ? "true" : "false");
                angle_filter_inverted_ = param.as_bool();

            } else if (param.get_name() == "scan_stamp") {
                if (param.as_string() != "mid" && param.as_string() != "start") {
                    result.successful = false;
                    result.reason = "scan_stamp must be \"mid\" or \"start\"";
                    return result;
                }
                RCLCPP_INFO(this->get_logger(), "Updating scan_stamp to: %s", param.as_string().c_str());
                scan_stamp_ = param.as_string();
            }
        }
        return result;
    }

    void init_param()
    {
        this->declare_parameter<std::string>("channel_type","serial");
        this->declare_parameter<std::string>("tcp_ip", "192.168.0.7");
        this->declare_parameter<int>("tcp_port", 20108);
        this->declare_parameter<std::string>("udp_ip","192.168.11.2");
        this->declare_parameter<int>("udp_port",8089);
        this->declare_parameter<std::string>("serial_port", "/dev/ttyUSB0");
        this->declare_parameter<int>("serial_baudrate",1000000);
        this->declare_parameter<std::string>("frame_id","laser_frame");
        this->declare_parameter<bool>("inverted", false);
        this->declare_parameter<bool>("angle_compensate", false);
        this->declare_parameter<std::string>("scan_mode",std::string());
        this->declare_parameter<float>("scan_frequency",10);
        this->declare_parameter<double>("angle_min_degrees", 0.0);
        this->declare_parameter<double>("angle_max_degrees", 360.0);
        this->declare_parameter<bool>("angle_filter_inverted", false);
        // "mid": stamp = mean measurement time of the published rays. "start": the old stamp, taken
        // when grabScanDataHq() starts waiting, about half a revolution before the rays' mean.
        this->declare_parameter<std::string>("scan_stamp", "mid");
        
        this->get_parameter_or<std::string>("channel_type", channel_type, "serial");
        this->get_parameter_or<std::string>("tcp_ip", tcp_ip, "192.168.0.7"); 
        this->get_parameter_or<int>("tcp_port", tcp_port, 20108);
        this->get_parameter_or<std::string>("udp_ip", udp_ip, "192.168.11.2"); 
        this->get_parameter_or<int>("udp_port", udp_port, 8089);
        this->get_parameter_or<std::string>("serial_port", serial_port, "/dev/ttyUSB0"); 
        this->get_parameter_or<int>("serial_baudrate", serial_baudrate, 1000000);
        this->get_parameter_or<std::string>("frame_id", frame_id, "laser_frame");
        this->get_parameter_or<bool>("inverted", inverted, false);
        this->get_parameter_or<bool>("angle_compensate", angle_compensate, false);
        this->get_parameter_or<std::string>("scan_mode", scan_mode, std::string());
        if(channel_type == "udp")
            this->get_parameter_or<float>("scan_frequency", scan_frequency, 20.0);
        else
            this->get_parameter_or<float>("scan_frequency", scan_frequency, 10.0);
        
        double angle_min_deg, angle_max_deg;
        this->get_parameter_or<double>("angle_min_degrees", angle_min_deg, 0.0);
        this->get_parameter_or<double>("angle_max_degrees", angle_max_deg, 360.0);
        
        double internal_min_deg = normalize_angle_positive(angle_min_deg);
        double internal_max_deg = normalize_angle_positive(angle_max_deg);

        angle_min_ = DEG2RAD(internal_min_deg);
        angle_max_ = DEG2RAD(internal_max_deg);
        
        this->get_parameter_or<bool>("angle_filter_inverted", angle_filter_inverted_, false);
        this->get_parameter_or<std::string>("scan_stamp", scan_stamp_, "mid");
        if (scan_stamp_ != "mid" && scan_stamp_ != "start") {
            RCLCPP_WARN(this->get_logger(), "Unknown scan_stamp \"%s\", using \"mid\"", scan_stamp_.c_str());
            scan_stamp_ = "mid";
        }
        RCLCPP_INFO(this->get_logger(), "scan_stamp: %s", scan_stamp_.c_str());

        RCLCPP_INFO(this->get_logger(), "User angle range set to [%.2f, %.2f] deg. Internal range: [%.2f, %.2f] deg. Inverted: %s", 
            angle_min_deg, angle_max_deg, internal_min_deg, internal_max_deg, angle_filter_inverted_ ? "true" : "false");
    }

    bool getSLLIDARDeviceInfo(ILidarDriver * drv)
    {
        sl_result     op_result;
        sl_lidar_response_device_info_t devinfo;

        op_result = drv->getDeviceInfo(devinfo);
        if (SL_IS_FAIL(op_result)) {
            if (op_result == SL_RESULT_OPERATION_TIMEOUT) {
                RCLCPP_ERROR(this->get_logger(),"Error, operation time out. SL_RESULT_OPERATION_TIMEOUT! ");
            } else {
                RCLCPP_ERROR(this->get_logger(),"Error, unexpected error, code: %x",op_result);
            }
            return false;
        }

        char sn_str[37] = {'\0'}; 
        for (int pos = 0; pos < 16 ;++pos) {
            sprintf(sn_str + (pos * 2),"%02X", devinfo.serialnum[pos]);
        }
        RCLCPP_INFO(this->get_logger(),"SLLidar S/N: %s",sn_str);
        RCLCPP_INFO(this->get_logger(),"Firmware Ver: %d.%02d",devinfo.firmware_version>>8, devinfo.firmware_version & 0xFF);
        RCLCPP_INFO(this->get_logger(),"Hardware Rev: %d",(int)devinfo.hardware_version);
        return true;
    }

    bool checkSLLIDARHealth(ILidarDriver * drv)
    {
        sl_result     op_result;
        sl_lidar_response_device_health_t healthinfo;
        op_result = drv->getHealth(healthinfo);
        if (SL_IS_OK(op_result)) { 
            RCLCPP_INFO(this->get_logger(),"SLLidar health status : %d", healthinfo.status);
            if(healthinfo.status == SL_LIDAR_STATUS_OK) {
                RCLCPP_INFO(this->get_logger(),"SLLidar health status : OK.");
                return true;
            } else if (healthinfo.status == SL_LIDAR_STATUS_WARNING) {
                RCLCPP_INFO(this->get_logger(),"SLLidar health status : Warning.");
                return true;
            } else {
                 RCLCPP_ERROR(this->get_logger(),"Error, SLLidar internal error detected. Please reboot the device to retry.");
                 return false;
            }
        } else {
            RCLCPP_ERROR(this->get_logger(),"Error, cannot retrieve SLLidar health code: %x", op_result);
            return false;
        }
    }

    bool stop_motor(const std::shared_ptr<std_srvs::srv::Empty::Request> req, std::shared_ptr<std_srvs::srv::Empty::Response> res)
    {
        (void)req; (void)res;
        if(!drv) return false;
        RCLCPP_DEBUG(this->get_logger(),"Stop motor");
        drv->setMotorSpeed(0);
        return true;
    }

    bool start_motor(const std::shared_ptr<std_srvs::srv::Empty::Request> req, std::shared_ptr<std_srvs::srv::Empty::Response> res)
    {
        (void)req; (void)res;
        if(!drv) return false;
        if(drv->isConnected())
        {
            RCLCPP_DEBUG(this->get_logger(),"Start motor");
            sl_result ans = drv->setMotorSpeed();
            if (SL_IS_FAIL(ans)) {
                RCLCPP_WARN(this->get_logger(), "Failed to start motor: %08x", ans);
                return false;
            }
            ans = drv->startScan(0,1);
            if (SL_IS_FAIL(ans)) {
                RCLCPP_WARN(this->get_logger(), "Failed to start scan: %08x", ans);
            }
        } else {
            RCLCPP_INFO(this->get_logger(),"lost connection");
            return false;
        }
        return true;
    }

    static float getAngle(const sl_lidar_response_measurement_node_hq_t& node)
    {
        return node.angle_z_q14 * 90.f / 16384.f;
    }

    // Mean measurement time of the rays in nodes. The SDK timestamps the first sample of each
    // revolution (CLOCK_MONOTONIC, transmission delay already removed); a sample at hardware angle a
    // was measured about a/360 of a revolution after it.
    rclcpp::Time measured_stamp(sl_u64 begin_us, size_t raw_count,
                                const std::vector<sl_lidar_response_measurement_node_hq_t>& nodes)
    {
        const rclcpp::Time ros_now = this->now();
        const int64_t mono_now_us = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        const rclcpp::Time begin = ros_now - rclcpp::Duration::from_nanoseconds((mono_now_us - (int64_t)begin_us) * 1000);
        const double revolution = raw_count * us_per_sample_ * 1e-6;
        double frac = 0.0;
        for (const auto& n : nodes) frac += getAngle(n) / 360.0;
        frac /= nodes.size();
        RCLCPP_INFO_THROTTLE(this->get_logger(), *this->get_clock(), 60000,
            "scan_stamp mid: revolution began %.1f ms ago, lasts %.1f ms (%zu samples), stamp at %.0f%% of it",
            (ros_now - begin).seconds() * 1e3, revolution * 1e3, raw_count, frac * 100);
        return begin + rclcpp::Duration::from_seconds(frac * revolution);
    }

    void publish_scan(rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr& pub,
                  const std::vector<sl_lidar_response_measurement_node_hq_t>& nodes_to_publish,
                  rclcpp::Time start,
                  double scan_time, bool inverted,
                  float max_distance,
                  std::string frame_id)
    {
        if (nodes_to_publish.empty()) return;
        
        auto scan_msg = std::make_shared<sensor_msgs::msg::LaserScan>();

        scan_msg->header.stamp = start;
        scan_msg->header.frame_id = frame_id;

        // The first and last points in our correctly-ordered vector define the boundaries.
        float min_angle_hw = DEG2RAD(getAngle(nodes_to_publish.front()));
        float max_angle_hw = DEG2RAD(getAngle(nodes_to_publish.back()));

        // Convert hardware angles (0-360, CW) to ROS angles (-180-180, CCW)
        // The transformation is: ros_angle = PI - hardware_angle
        float angle_max_ros = M_PI - min_angle_hw;
        float angle_min_ros = M_PI - max_angle_hw;
        
        scan_msg->angle_min = angle_min_ros;
        scan_msg->angle_max = angle_max_ros;

        // Handle the case where the scan wraps around PI, ROS angles should be [-PI, PI]
        if (scan_msg->angle_min > scan_msg->angle_max) {
             scan_msg->angle_min -= 2 * M_PI;
        }
        
        scan_msg->angle_increment = (scan_msg->angle_max - scan_msg->angle_min) / (double)(nodes_to_publish.size() - 1);
        scan_msg->scan_time = scan_time;
        scan_msg->time_increment = scan_time / (double)(nodes_to_publish.size() - 1);
        scan_msg->range_min = 0.05;
        scan_msg->range_max = max_distance;

        scan_msg->ranges.resize(nodes_to_publish.size());
        scan_msg->intensities.resize(nodes_to_publish.size());

        // The data needs to be reversed to match the new CCW coordinate frame.
        for (size_t i = 0; i < nodes_to_publish.size(); ++i) {
            size_t index = (inverted) ? i : (nodes_to_publish.size() - 1 - i);
            float read_value = (float) nodes_to_publish[index].dist_mm_q2/4.0f/1000;
            scan_msg->ranges[i] = (read_value == 0.0) ? std::numeric_limits<float>::infinity() : read_value;
            scan_msg->intensities[i] = (float) (nodes_to_publish[index].quality >> 2);
        }
        
        pub->publish(*scan_msg);
    }

public:    
    int work_loop()
    {        
        init_param();
        RCLCPP_INFO(this->get_logger(),"SLLidar running on ROS2 package SLLidar.ROS2 SDK Version:" ROS2VERSION ", SLLIDAR SDK Version:%d.%d.%d", SL_LIDAR_SDK_VERSION_MAJOR, SL_LIDAR_SDK_VERSION_MINOR, SL_LIDAR_SDK_VERSION_PATCH);
    
        sl_result     op_result;
        drv = *createLidarDriver();
        IChannel* _channel;
        if(channel_type == "tcp"){ _channel = *createTcpChannel(tcp_ip, tcp_port); }
        else if(channel_type == "udp"){ _channel = *createUdpChannel(udp_ip, udp_port); }
        else{ _channel = *createSerialPortChannel(serial_port, serial_baudrate); }
        
        if (SL_IS_FAIL((drv)->connect(_channel))) {
            RCLCPP_ERROR(this->get_logger(),"Error, cannot connect to the specified device.");
            delete drv;
            return -1;
        }
        
        if (!getSLLIDARDeviceInfo(drv) || !checkSLLIDARHealth(drv)) {
            return -1;
        }

        stop_motor_service = this->create_service<std_srvs::srv::Empty>("stop_motor", std::bind(&SLlidarNode::stop_motor,this,std::placeholders::_1,std::placeholders::_2));
        start_motor_service = this->create_service<std_srvs::srv::Empty>("start_motor", std::bind(&SLlidarNode::start_motor,this,std::placeholders::_1,std::placeholders::_2));

        drv->setMotorSpeed();
        LidarScanMode current_scan_mode;
        op_result = drv->startScan(false, true, 0, &current_scan_mode);

        if(!SL_IS_OK(op_result))
        {
            RCLCPP_ERROR(this->get_logger(),"Can not start scan: %08x!", op_result);
            return -1;
        }
        max_distance = (float)current_scan_mode.max_distance;
        us_per_sample_ = current_scan_mode.us_per_sample;
        
        // Re-enable calculation for angle_compensate_multiple
        angle_compensate_multiple = (int)(1000*1000/current_scan_mode.us_per_sample/scan_frequency)/360.0 + 1;
        if(angle_compensate_multiple < 1) angle_compensate_multiple = 1.0;


        rclcpp::Time start_scan_time;
        rclcpp::Time end_scan_time;
        double scan_duration;
        while (rclcpp::ok() && !need_exit) {
            sl_lidar_response_measurement_node_hq_t nodes[8192];
            size_t   count = _countof(nodes);

            sl_u64 scan_begin_us = 0;
            start_scan_time = this->now();
            op_result = drv->grabScanDataHqWithTimeStamp(nodes, count, scan_begin_us);
            end_scan_time = this->now();
            scan_duration = (end_scan_time - start_scan_time).seconds();

            if (op_result == SL_RESULT_OK) {
                op_result = drv->ascendScanData(nodes, count);
                if (op_result == SL_RESULT_OK) {
                    
                    std::vector<sl_lidar_response_measurement_node_hq_t> final_nodes;
                    
                    if (angle_compensate) {
                        const int angle_compensate_nodes_count = 360 * angle_compensate_multiple;
                        auto angle_compensate_nodes = new sl_lidar_response_measurement_node_hq_t[angle_compensate_nodes_count];
                        memset(angle_compensate_nodes, 0, angle_compensate_nodes_count * sizeof(sl_lidar_response_measurement_node_hq_t));

                        int angle_compensate_offset = 0;
                        for(size_t i = 0; i < count; i++ ) {
                            if (nodes[i].dist_mm_q2 != 0) {
                                float angle = getAngle(nodes[i]);
                                int angle_value = (int)(angle * angle_compensate_multiple);
                                if ((angle_value - angle_compensate_offset) < 0) angle_compensate_offset = angle_value;
                                for (size_t j = 0; j < angle_compensate_multiple; j++) {
                                    int angle_compensate_nodes_index = angle_value - angle_compensate_offset + j;
                                    if(angle_compensate_nodes_index >= angle_compensate_nodes_count)
                                        angle_compensate_nodes_index = angle_compensate_nodes_count - 1;
                                    angle_compensate_nodes[angle_compensate_nodes_index] = nodes[i];
                                }
                            }
                        }

                        // Filter the compensated data
                        bool is_wrap_around = (angle_min_ > angle_max_);
                        if (is_wrap_around) {
                            std::vector<sl_lidar_response_measurement_node_hq_t> part1, part2;
                            for (int k = 0; k < angle_compensate_nodes_count; ++k) {
                                if (angle_compensate_nodes[k].dist_mm_q2 == 0) continue;
                                float angle_rad = DEG2RAD(getAngle(angle_compensate_nodes[k]));
                                bool in_range = (angle_rad >= angle_min_ || angle_rad <= angle_max_);
                                if (in_range != angle_filter_inverted_) {
                                    if (angle_rad >= angle_min_) part2.push_back(angle_compensate_nodes[k]);
                                    else part1.push_back(angle_compensate_nodes[k]);
                                }
                            }
                            final_nodes.insert(final_nodes.end(), part2.begin(), part2.end());
                            final_nodes.insert(final_nodes.end(), part1.begin(), part1.end());
                        } else {
                            for (int k = 0; k < angle_compensate_nodes_count; ++k) {
                                if (angle_compensate_nodes[k].dist_mm_q2 == 0) continue;
                                float angle_rad = DEG2RAD(getAngle(angle_compensate_nodes[k]));
                                bool in_range = (angle_rad >= angle_min_ && angle_rad <= angle_max_);
                                if (in_range != angle_filter_inverted_) {
                                    final_nodes.push_back(angle_compensate_nodes[k]);
                                }
                            }
                        }
                        delete[] angle_compensate_nodes;

                    } else {
                        // Filter raw data
                        bool is_wrap_around = (angle_min_ > angle_max_);
                        if (is_wrap_around) {
                            std::vector<sl_lidar_response_measurement_node_hq_t> part1, part2;
                            for (size_t i = 0; i < count; ++i) {
                                float angle_rad = DEG2RAD(getAngle(nodes[i]));
                                bool in_range = (angle_rad >= angle_min_ || angle_rad <= angle_max_);
                                if (in_range != angle_filter_inverted_) {
                                    if (angle_rad >= angle_min_) part2.push_back(nodes[i]);
                                    else part1.push_back(nodes[i]);
                                }
                            }
                            final_nodes.insert(final_nodes.end(), part2.begin(), part2.end());
                            final_nodes.insert(final_nodes.end(), part1.begin(), part1.end());
                        } else {
                            for (size_t i = 0; i < count; ++i) {
                                float angle_rad = DEG2RAD(getAngle(nodes[i]));
                                bool in_range = (angle_rad >= angle_min_ && angle_rad <= angle_max_);
                                if (in_range != angle_filter_inverted_) {
                                    final_nodes.push_back(nodes[i]);
                                }
                            }
                        }
                    }
                    
                    if (!final_nodes.empty()) {
                        const rclcpp::Time stamp = (scan_stamp_ == "mid")
                            ? measured_stamp(scan_begin_us, count, final_nodes) : start_scan_time;
                        publish_scan(scan_pub, final_nodes, stamp, scan_duration, inverted, max_distance, frame_id);
                    }
                }
            }
            rclcpp::spin_some(this->get_node_base_interface());
        }

        drv->setMotorSpeed(0);
        drv->stop();
        RCLCPP_INFO(this->get_logger(),"Stop motor");
        return 0;
    }

  private:
    rclcpp::Publisher<sensor_msgs::msg::LaserScan>::SharedPtr scan_pub;
    rclcpp::Service<std_srvs::srv::Empty>::SharedPtr start_motor_service, stop_motor_service;
    OnSetParametersCallbackHandle::SharedPtr param_callback_handle_;

    std::string channel_type, tcp_ip, udp_ip, serial_port, frame_id, scan_mode;
    int tcp_port = 20108, udp_port = 8089, serial_baudrate = 115200;
    bool inverted = false;
    bool angle_compensate = false; // Default set to false, but user can override in YAML/launch
    float max_distance = 8.0, scan_frequency;
    size_t angle_compensate_multiple = 1;
    double angle_min_ = 0.0, angle_max_ = 2.0 * M_PI;
    bool angle_filter_inverted_ = false;
    std::string scan_stamp_ = "mid";
    float us_per_sample_ = 0.0f;

    ILidarDriver * drv;    
};

void ExitHandler(int sig)
{
    (void)sig;
    need_exit = true;
}

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);  
  auto sllidar_node = std::make_shared<SLlidarNode>();
  signal(SIGINT,ExitHandler);
  int ret = sllidar_node->work_loop();
  rclcpp::shutdown();
  return ret;
}