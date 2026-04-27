################################################################################
# Set minimum required version of cmake, project name and compile options
################################################################################
cmake_minimum_required(VERSION 3.5)
project(sllidar_ros2)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 14)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

if(MSVC)
  add_compile_definitions(
    _USE_MATH_DEFINES
  )
endif()

set(SLLIDAR_SDK_PATH "./sdk/")

FILE(GLOB SLLIDAR_SDK_SRC 
  "${SLLIDAR_SDK_PATH}/src/arch/linux/*.cpp"
  "${SLLIDAR_SDK_PATH}/src/hal/*.cpp"
  "${SLLIDAR_SDK_PATH}/src/*.cpp"
  "${SLLIDAR_SDK_PATH}/src/dataunpacker/*.cpp"
  "${SLLIDAR_SDK_PATH}/src/dataunpacker/unpacker/*.cpp"
)

################################################################################
# Find ament packages and libraries for ament and system dependencies
################################################################################
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_srvs REQUIRED)

################################################################################
# Build
################################################################################
include_directories(
  ${SLLIDAR_SDK_PATH}/include
  ${SLLIDAR_SDK_PATH}/src
  ${Boost_INCLUDE_DIRS}
)

add_executable(sllidar_node	src/sllidar_node.cpp ${SLLIDAR_SDK_SRC})
# target_link_libraries(sllidar_node ${ament_cmake_LIBRARIES})
ament_target_dependencies(sllidar_node
  rclcpp
  std_srvs
  sensor_msgs
)

add_executable(sllidar_client src/sllidar_client.cpp)
ament_target_dependencies(sllidar_client
  rclcpp
  std_srvs
  sensor_msgs
)

add_executable(sllidar_node_filter	src/sllidar_node_filter.cpp ${SLLIDAR_SDK_SRC})
ament_target_dependencies(sllidar_node_filter
  rclcpp
  std_srvs
  sensor_msgs
)

################################################################################
# Install
################################################################################
install(DIRECTORY launch rviz config
  DESTINATION share/${PROJECT_NAME}
)

install(
  TARGETS sllidar_node sllidar_client sllidar_node_filter
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

################################################################################
# Macro for ament package
################################################################################
ament_export_dependencies(rclcpp)
ament_export_dependencies(std_msgs)
ament_export_dependencies(sensor_msgs)
ament_export_include_directories(include)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_cmake_pytest REQUIRED)
  find_package(launch_testing_ament_cmake REQUIRED)

  # --- Component Tests for sllidar_node_filter (Independent Executables) ---
  ament_add_gtest(test_sllidar_node_filter_startup_and_params test/component/test_sllidar_node_filter_startup_and_params.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_filter_startup_and_params PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_filter_startup_and_params rclcpp sensor_msgs std_srvs)

  ament_add_gtest(test_sllidar_node_filter_motor_services test/component/test_sllidar_node_filter_motor_services.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_filter_motor_services PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_filter_motor_services rclcpp sensor_msgs std_srvs)

  ament_add_gtest(test_sllidar_node_filter_angle_filtering_logic test/component/test_sllidar_node_filter_angle_filtering_logic.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_filter_angle_filtering_logic PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_filter_angle_filtering_logic rclcpp sensor_msgs std_srvs)

  ament_add_gtest(test_sllidar_node_filter_health test/component/test_sllidar_node_filter_health.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_filter_health PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_filter_health rclcpp sensor_msgs std_srvs)

  ament_add_gtest(test_sllidar_node_filter_scan_publish test/component/test_sllidar_node_filter_scan_publish.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_filter_scan_publish PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_filter_scan_publish rclcpp sensor_msgs std_srvs)

  # --- Component Tests for sllidar_node (Independent Executables) ---
  ament_add_gtest(test_sllidar_node_scan_publish test/component/test_sllidar_node_scan_publish.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_scan_publish PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_scan_publish rclcpp sensor_msgs std_srvs)

  ament_add_gtest(test_sllidar_node_startup_and_params test/component/test_sllidar_node_startup_and_params.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_startup_and_params PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_startup_and_params rclcpp sensor_msgs std_srvs)

  ament_add_gtest(test_sllidar_node_filter_work_loop test/component/test_sllidar_node_filter_work_loop.cpp ${SLLIDAR_SDK_SRC})
  target_include_directories(test_sllidar_node_filter_work_loop PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_filter_work_loop rclcpp sensor_msgs std_srvs)

  # --- Black-Box Component Tests (C++ GTest + Launch Python) ---
  # 1. 宣告 C++ 測試執行檔，標記為 SKIP_TEST，因為它必須由 Launch 腳本啟動
  ament_add_gtest(test_sllidar_node_filter_startup_robustness test/component/test_sllidar_node_filter_startup_robustness.cpp SKIP_TEST)
  target_include_directories(test_sllidar_node_filter_startup_robustness PRIVATE ${SLLIDAR_SDK_PATH}/include src)
  ament_target_dependencies(test_sllidar_node_filter_startup_robustness rclcpp sensor_msgs std_srvs)
   
  install(TARGETS 
    test_sllidar_node_filter_startup_robustness
    RUNTIME DESTINATION lib/${PROJECT_NAME}
  )

  add_launch_test(test/component/test_sllidar_node_filter_startup_robustness.launch.py)
  add_launch_test(test/component/test_sllidar_client_logic.launch.py)
endif()

ament_package()
