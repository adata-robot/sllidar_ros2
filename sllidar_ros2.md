# `sllidar_ros2` - 開發規格與技術手冊

## 1. 專案簡介

本文件為 `sllidar_ros2` 套件提供詳細的開發規格與技術細節。`sllidar_ros2` 作為一個硬體驅動程式，旨在為 SLAMTEC 系列的 2D 雷射雷達 (Lidar) 提供一個標準、高效的 ROS 2 介面。

本文件將作為後續進行單元測試、組件測試與整合測試的唯一開發依據 (Source of Truth)。

### a. 套件與文件結構

`sllidar_ros2` 套件的關鍵文件與源碼結構如下：

```
sllidar_ros2/
├── src/
│   ├── sllidar_node.cpp          # 標準雷達驅動節點
│   ├── sllidar_node_filter.cpp   # 具備動態角度過濾功能的增強版節點
│   └── sllidar_client.cpp        # 用於調試的簡易數據訂閱客戶端
│
├── launch/
│   ├── sllidar_a1_launch.py      # A1 型號雷達的啟動腳本
│   └── ...                       # 其他型號雷達的啟動腳本
│
├── sdk/                          # Slamtec Lidar SDK 核心庫
│
└── test/
    ├── component/
    ├── integration/
    └── unit/
```

### b. 組件互動架構圖

`sllidar_ros2` 的核心是一個驅動節點，它直接與硬體通訊，並將資料轉換為 ROS 2 的標準訊息格式。同時提供一個客戶端工具用於快速驗證。

圖中的 `sllidar_node` 與 `sllidar_node_filter` 是功能上相互替代的 Lidar 驅動節點。在實際運行時，通常只會啟用其中一個，`sllidar_node_filter` 提供了額外的動態角度濾波功能。

```
                          +--------------------------+
                          |      SLAMTEC Lidar       |
                          |        (Hardware)        |
                          +-------------+------------+
                                        |
                                        | (Serial / TCP / UDP)
                                        v
+-------------------------------------------------------------------------------+
|                   sllidar_node / sllidar_node_filter (C++)                    |
|                    （讀取硬體原始數據, 轉換為 LaserScan 格式）                     |
|                                                                               |
| 發布 （Publish）                        提供服務 （Service）                     |
|  └─ /scan (sensor_msgs/msg/LaserScan)   ├─ /start_motor (std_srvs/srv/Empty)  |
|                                         └─ /stop_motor (std_srvs/srv/Empty)   |
|                                                                               |
+-------------------^-----------------------------------------------------------+
                    |  |                                   |
(ROS2 Service Call) |  | /scan                             | /scan
                    |  v                                   v
     +--------------------------------+   +--------------------------------+
     |      其他 ROS 2 應用程式         |   |      sllidar_client（C++）      |
     | （SLAM, Navigation, RViz2 等）  |   | （訂閱 /scan 並打印至 Console）   |
     +--------------------------------+   +--------------------------------+
```

## 2. C++ 節點詳細規格

套件內包含兩個核心驅動節點與一個調試客戶端。`sllidar_node_filter` 是 `sllidar_node` 的超集，包含了所有基礎功能並增加了動態濾波。開發與測試應優先考慮使用 `sllidar_node_filter`。

### `sllidar_node` / `sllidar_node_filter`

*   **用途**: 作為與雷達硬體直接通訊的橋樑，負責啟動/停止雷達、抓取掃描數據，並將其發布至 ROS 2 網路。
*   **發布的主題 (Published Topics)**:
    *   **`/scan`** (`sensor_msgs::msg::LaserScan`)
        *   **用途**: 發布 360 度的雷射掃描數據。
        *   **QoS**: `KeepLast(10)`
        *   **備註**: `sllidar_node_filter` 會根據濾波參數對此主題的輸出進行裁切。
*   **提供的服務 (Provided Services)**:
    *   **`/start_motor`** (`std_srvs::srv::Empty`)
        *   **用途**: 啟動雷達馬達並開始掃描數據。
        *   **請求 (Request)**: 空
        *   **回應 (Response)**: 空
    *   **`/stop_motor`** (`std_srvs::srv::Empty`)
        *   **用途**: 停止雷達馬達。
        *   **請求 (Request)**: 空
        *   **回應 (Response)**: 空

## 3. 公用程式與客戶端 (Utilities & Clients)

### `sllidar_client`

*   **用途**: 一個輕量級的調試工具。它會訂閱 `/scan` 主題，並將接收到的每一個雷射點的角度和距離數據打印到主控台 (Console)。
*   **主要目的**: 用於快速驗證 `sllidar_node` 或 `sllidar_node_filter` 是否成功啟動並正確地發布數據，無需啟動 RViz2 等大型圖形化工具。
*   **執行方式**:
    ```bash
    ros2 run sllidar_ros2 sllidar_client
    ```

## 4. ROS 參數 (Parameters)

節點的行為可以透過 ROS 參數進行高度配置。所有參數皆在節點啟動時載入。

### a) 通訊配置 (Communication Parameters)

| 參數名稱          | 型別 (Type) | 預設值           | 說明                                                              |
| :---------------- | :---------- | :--------------- | :---------------------------------------------------------------- |
| `channel_type`    | `string`    | `"serial"`       | 通訊方式。可選值為 `"serial"`, `"tcp"`, 或 `"udp"`。            |
| `serial_port`     | `string`    | `"/dev/ttyUSB0"` | 當 `channel_type` 為 `serial` 時，指定序列埠的裝置路徑。        |
| `serial_baudrate` | `int`       | `1000000`        | 序列埠鮑率。**注意**: 不同型號的雷達（如 A1/A2 vs S2）需要不同的鮑率。 |
| `tcp_ip`          | `string`    | `"192.168.0.7"`  | 當 `channel_type` 為 `tcp` 時，指定雷達的 IP 位址。             |
| `tcp_port`        | `int`       | `20108`          | TCP 通訊端口。                                                    |
| `udp_ip`          | `string`    | `"192.168.11.2"` | 當 `channel_type` 為 `udp` 時，指定雷達的 IP 位址。             |
| `udp_port`        | `int`       | `8089`           | UDP 通訊端口。                                                    |

### b) 雷達配置 (Lidar Configuration Parameters)

| 參數名稱           | 型別 (Type) | 預設值        | 說明                                                                                                  |
| :----------------- | :---------- | :------------ | :---------------------------------------------------------------------------------------------------- |
| `frame_id`         | `string`    | `"laser_frame"` | 發布的 `LaserScan` 訊息中所使用的 TF 座標系 (frame) ID。                                              |
| `inverted`         | `bool`      | `false`       | 是否反轉掃描數據的方向 (順時針/逆時針)。                                                              |
| `angle_compensate` | `bool`      | `false`       | 是否啟用運動補償。當雷達在移動中掃描時，此功能可以修正因運動造成的點雲畸變。                          |
| `scan_mode`        | `string`    | `""` (空字串) | 指定雷達的特定掃描模式 (例如: "Standard", "Express", "Boost")。若為空，則使用 SDK 預設的最佳模式。 |
| `scan_frequency`   | `float`     | `10.0`        | 期望的掃描頻率 (Hz)。若 `channel_type` 為 `udp`，則預設值為 `20.0`。實際頻率取決於硬體性能。         |

### c) 角度濾波配置 (Angle Filtering - `sllidar_node_filter` only)

這些參數**僅適用於 `sllidar_node_filter` 節點**，並且支援在節點執行期間透過 `ros2 param set` 進行**動態重配置**。

| 參數名稱                | 型別 (Type) | 預設值  | 說明                                                                                                    |
| :---------------------- | :---------- | :------ | :------------------------------------------------------------------------------------------------------ |
| `angle_min_degrees`     | `double`    | `0.0`   | 掃描數據的最小角度裁切值 (單位: 度)。所有小於此角度的數據點將被移除。                                  |
| `angle_max_degrees`     | `double`    | `360.0` | 掃描數據的最大角度裁切值 (單位: 度)。所有大於此角度的數據點將被移除。                                  |
| `angle_filter_inverted` | `bool`      | `false` | 是否反轉濾波邏輯。若設為 `true`，則**僅保留** `angle_min` 到 `angle_max` 範圍**之外**的數據。     |

**邊界值與行為說明:**
*   角度值會被正規化至 `[0, 360)` 範圍內進行比較。
*   當 `angle_min_degrees` 大於 `angle_max_degrees` 時 (例如 min=300, max=60)，系統會自動處理環繞情況，正確過濾跨越 0 度線的區域。

### d) 濾波功能使用範例 (Usage Examples)

以下範例展示如何組合使用角度濾波參數以實現特定需求。

**範例 1: 僅保留雷達後方視野 (90° 至 270°)**

此場景需要排除機器人前方 0° 到 90° 以及 270° 到 360° 的數據。

```bash
# 透過 Launch 啟動時設定
ros2 launch sllidar_ros2 filter_sllidar_s2e.launch.py angle_min_degrees:=90.0 angle_max_degrees:=270.0 angle_filter_inverted:=false
```

**範例 2: 僅保留雷達前方視野 (排除後方 90° 至 270°)**

此場景設定要移除的區間，並將 `inverted` 設為 `true`。

```bash
# 於節點執行期間動態設定
ros2 param set /sllidar_node_filter angle_min_degrees 90.0
ros2 param set /sllidar_node_filter angle_max_degrees 270.0
ros2 param set /sllidar_node_filter angle_filter_inverted true
```

**範例 3: 保留一個跨越 0 度的環繞區間 (例如 315° 至 45°)**

將 `min` 設定大於 `max`，節點會自動處理環繞情況。

```bash
# 於節點執行期間動態設定
ros2 param set /sllidar_node_filter angle_min_degrees 315.0
ros2 param set /sllidar_node_filter angle_max_degrees 45.0
ros2 param set /sllidar_node_filter angle_filter_inverted false
```

## 5. 啟動腳本 (Launch Files)

`launch/` 目錄下為不同型號的 SLAMTEC 雷達提供了預設的啟動腳本。這些腳本的主要作用是：
1.  啟動 `sllidar_node` 或 `sllidar_node_filter` 節點。
2.  為對應的雷達型號傳入正確的 `serial_baudrate` 和 `scan_mode` 等參數。

**範例**: `view_sllidar_a1_launch.py` 除了啟動 `sllidar_node` 外，還會啟動 RViz2 並載入預設配置，方便使用者即時視覺化雷達數據。