# Test: sllidar_ros2 完整測試規格書

本文件詳盡記錄 `sllidar_ros2` 專案中所有的組件測試與整合測試案例。本文件以**「最高完整度」**為原則，為開發與測試人員提供極度透明的資訊，涵蓋測試架構、邏輯說明，以及**每一項獨立測項的精確輸入輸出 (I/O) 對應表**。

本文件所有測項皆嚴格依據 `sllidar_ros2.md` 開發文件與 `test/Specific_Testing_Rules.md` 專屬規範進行設計。

---
---

## 目錄 (Table of Contents)
- [1. 組件測試 (Component Tests)](#1-組件測試-component-tests)
  - [1.1 硬體狀態與連線檢查驗證 (白箱)](#11-硬體狀態與連線檢查驗證-白箱)
    - [1.1.1 狀態回報邏輯](#111-狀態回報邏輯)
      - [1.1.1.1 硬體狀態正常](#1111-硬體狀態正常)
      - [1.1.1.2 硬體狀態警告](#1112-硬體狀態警告)
      - [1.1.1.3 硬體狀態錯誤](#1113-硬體狀態錯誤)
      - [1.1.1.4 未知硬體狀態](#1114-未知硬體狀態)
      - [1.1.1.5 通訊超時](#1115-通訊超時)
    - [1.1.2 設備資訊獲取](#112-設備資訊獲取)
      - [1.1.2.1 成功獲取設備資訊](#1121-成功獲取設備資訊)
      - [1.1.2.2 獲取設備資訊超時](#1122-獲取設備資訊超時)
      - [1.1.2.3 獲取設備資訊失敗](#1123-獲取設備資訊失敗)
  - [1.2 發布邏輯與格式驗證 (白箱)](#12-發布邏輯與格式驗證-白箱)
    - [1.2.1 基礎格式與標頭](#121-基礎格式與標頭)
      - [1.2.1.1 Basic 訊息頭與欄位賦值正確性](#1211-basic-訊息頭與欄位賦值正確性)
    - [1.2.2 距離資料映射與反轉](#122-距離資料映射與反轉)
      - [1.2.2.1 Inverted 參數為 true 時的資料反轉邏輯](#1221-inverted-參數為-true-時的資料反轉邏輯)
      - [1.2.2.2 Inverted 參數為 false 時的資料正常邏輯](#1222-inverted-參數為-false-時的資料正常邏輯)
    - [1.2.3 異常資料處理](#123-異常資料處理)
      - [1.2.3.1 傳入空資料時的防禦邏輯](#1231-傳入空資料時的防禦邏輯)
    - [1.2.4 角度回繞補償驗證](#124-角度回繞補償驗證)
      - [1.2.4.1 觸發 publish_scan 內部的回繞邏輯](#1241-觸發-publish_scan-內部的回繞邏輯)
  - [1.3 白箱參數驗證 (Filter Node 專屬)](#13-白箱參數驗證-filter-node-專屬)
    - [1.3.1 節點基礎行為與參數初始化](#131-節點基礎行為與參數初始化)
      - [1.3.1.1 預設參數狀態驗證](#1311-預設參數狀態驗證)
      - [1.3.1.2 驗證 init_param() 執行後的邏輯預設值](#1312-驗證-init_param-執行後的邏輯預設值)
      - [1.3.1.3 自定義 frame_id 讀取驗證](#1313-自定義-frame_id-讀取驗證)
    - [1.3.2 參數正規化功能驗證](#132-參數正規化功能驗證)
      - [1.3.2.1 角度參數完整範圍正規化驗證](#1321-角度參數完整範圍正規化驗證)
    - [1.3.3 覆蓋率與多路徑驗證](#133-覆蓋率與多路徑驗證)
      - [1.3.3.1 不同 channel_type 之參數讀取覆蓋](#1331-不同-channel_type-之參數讀取覆蓋)
  - [1.4 白箱動態角度過濾驗證 (Filter Node 專屬)](#14-白箱動態角度過濾驗證-filter-node-專屬)
    - [1.4.1 標準區間過濾](#141-標準區間過濾)
      - [1.4.1.1 標準順向區間過濾 (90-180度)](#1411-標準順向區間過濾-90-180度)
      - [1.4.1.2 標準順向區間反轉過濾](#1412-標準順向區間反轉過濾)
    - [1.4.2 環繞區間過濾 (Wrap-around)](#142-環繞區間過濾-wrap-around)
      - [1.4.2.1 環繞區間過濾 (300-60度)](#1421-環繞區間過濾-300-60度)
      - [1.4.2.2 環繞區間反轉過濾](#1422-環繞區間反轉過濾)
    - [1.4.3 動態參數重配置驗證](#143-動態參數重配置驗證)
      - [1.4.3.1 執行中動態縮小過濾範圍](#1431-執行中動態縮小過濾範圍)
      - [1.4.3.2 執行中動態反轉過濾邏輯](#1432-執行中動態反轉過濾邏輯)
  - [1.5 馬達控制服務驗證 (Filter Node 專屬)](#15-馬達控制服務驗證-filter-node-專屬)
    - [1.5.1 服務邏輯與驅動互動 (白箱)](#151-服務邏輯與驅動互動-白箱)
      - [1.5.1.1 馬達停止指令轉發測試](#1511-馬達停止指令轉發測試)
      - [1.5.1.2 馬達啟動指令轉發測試](#1512-馬達啟動指令轉發測試)
    - [1.5.2 馬達控制服務防禦 (白箱)](#152-馬達控制服務防禦-白箱)
      - [1.5.2.1 連線前調用服務防禦](#1521-連線前調用服務防禦)
      - [1.5.2.2 馬達啟動設定速度失敗防禦](#1522-馬達啟動設定速度失敗防禦)
      - [1.5.2.3 馬達啟動掃描指令失敗分支](#1523-馬達啟動掃描指令失敗分支)
  - [1.6 客戶端輸出行為驗證 (sllidar_client)](#16-客戶端輸出行為驗證-sllidar_client)
    - [1.6.1 客戶端日誌打印驗證](#161-客戶端日誌打印驗證)
      - [1.6.1.1 接收掃描訊息之打印驗證](#1611-接收掃描訊息之打印驗證)
  - [1.7 啟動參數防禦性黑箱驗證](#17-啟動參數防禦性黑箱驗證)
    - [1.7.1 通訊參數邊界驗證](#171-通訊參數邊界驗證)
      - [1.7.1.1 無效 channel_type 防禦](#1711-無效-channel_type-防禦)
      - [1.7.1.2 無效 serial_port 防禦](#1712-無效-serial_port-防禦)
  - [1.8 白箱掃描迴圈驗證 (work_loop)](#18-白箱掃描迴圈驗證-work_loop)
- [測試報告](#測試報告)

---
---

## 1. 組件測試 (Component Tests)

### 1.0 組件測試架構圖

本測試層級採用 C++ GTest 框架，並根據測試目標分為**白箱**與**黑箱**兩種策略。

*   **白箱測試 (White-Box)**: 將被測節點類別 (`SLlidarNode`) 實例化於測試行程中。透過 `#define private public` 技術手段和共用的 `MockNodeDriver`，測試程式可以直接存取節點內部狀態、注入受控數據，並精確驗證核心演算法的內部邏輯。

*   **黑箱測試 (Black-Box)**: 透過 `launch_testing` 或等效的行程啟動機制，將節點作為一個獨立的行程來運行。測試程式從外部（例如，透過傳遞命令列參數）提供輸入，並觀測其外部行為（例如，日誌輸出、啟動成功或失敗）來驗證其防禦性能力。

```text
+---------------------------------------------------------------------------------+
|                              C++ GTest Client Node                              |
|                   (測試案例、參數動態注入、邊界數據模擬、內部狀態斷言)                 |
+-----------+-------------------------+-------------------------+--------^--------+
            |                         |                         |        |
            | 1. Parameter Set        | 2. Service Call         |        | 5. Verify Internal
            |    (angle_max_degrees)  |    (/start_motor)       |        |    State & Output
            v                         v                         |        |
+-----------+-------------------------+-------------------------+--------+--------+
|                      SLlidarNode / sllidar_node_filter                          |
|                              (待測單元, DUT)                                     |
|                                                                                 |
|  +---------------------------+        +--------------------------------------+  |
|  | Normalization Logic       |        | Filter Algorithm (Wrap-around)       |  |
|  +---------------------------+        +--------------------------------------+  |
|                                                                                 |
+-----------+------------------------------------------------------------^--------+
            |                                                            |
            | 3. SDK Command (setMotorSpeed)                             | 4. Mock Scan Data
            v                                                            |    (grabScanDataHq)
+-----------+------------------------------------------------------------+--------+
|                           MockNodeDriver (Injected)                             |
|                          (模擬硬體回饋與驅動層狀態監控)                            |
+---------------------------------------------------------------------------------+
```

---

### 1.1 硬體狀態與連線檢查驗證 (白箱)
*   **共用邏輯標頭檔**：`shared_health_tests.hpp`
*   **測試實例**：`test_sllidar_node_filter_health.cpp`
*   **測試目標**：驗證節點在面對雷達硬體回報不同健康狀態或連線異常時，是否能正確攔截並給出預期的布林回傳值。

### 1.1.1 狀態回報邏輯

### 1.1.1.1 硬體狀態正常
*   **測項名稱**：`CheckHealthStatusOk`
*   **說明**：模擬雷達回報 `SL_LIDAR_STATUS_OK`。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且狀態為 `SL_LIDAR_STATUS_OK` | `checkSLLIDARHealth` 回傳 `true` | 確認正常狀態處理。 |

### 1.1.1.2 硬體狀態警告
*   **測項名稱**：`CheckHealthStatusWarning`
*   **說明**：模擬雷達回報 `SL_LIDAR_STATUS_WARNING`。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且狀態為 `SL_LIDAR_STATUS_WARNING` | `checkSLLIDARHealth` 回傳 `true` | 確認警告狀態不應中斷節點運行。 |

### 1.1.1.3 硬體狀態錯誤
*   **測項名稱**：`CheckHealthStatusError`
*   **說明**：模擬雷達回報 `SL_LIDAR_STATUS_ERROR`。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且狀態為 `SL_LIDAR_STATUS_ERROR` | `checkSLLIDARHealth` 回傳 `false` | 確認嚴重硬體錯誤會標記為不健康。 |

### 1.1.1.4 未知硬體狀態
*   **測項名稱**：`CheckHealthStatusUnknown`
*   **說明**：模擬雷達回報未定義的狀態碼。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且狀態為 `99` (未知) | `checkSLLIDARHealth` 回傳 `false` | 防止未預期的狀態導致未定義行為。 |

### 1.1.1.5 通訊超時
*   **測項名稱**：`CheckHealthCommError`
*   **說明**：模擬與雷達通訊請求健康狀態時發生超時。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且操作結果為 `TIMEOUT` | `checkSLLIDARHealth` 回傳 `false` | 確認通訊中斷攔截。 |

### 1.1.2 設備資訊獲取

### 1.1.2.1 成功獲取設備資訊
*   **測項名稱**：`GetDeviceInfoSuccess`

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且操作結果為 `OK` | `getSLLIDARDeviceInfo` 回傳 `true` | 確認能正確發送請求並解析回傳結果。 |

### 1.1.2.2 獲取設備資訊超時
*   **測項名稱**：`GetDeviceInfoTimeout`

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且操作結果為 `TIMEOUT` | `getSLLIDARDeviceInfo` 回傳 `false` | 確認超時攔截。 |

### 1.1.2.3 獲取設備資訊失敗
*   **測項名稱**：`GetDeviceInfoOtherError`

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 Mock Driver 且操作結果為 `FAIL` | `getSLLIDARDeviceInfo` 回傳 `false` | 確認一般錯誤攔截。 |

---

### 1.2 發布邏輯與格式驗證 (白箱)
*   **測試檔名稱**：`test_sllidar_node_filter_scan_publish.cpp`
*   **測試目標**：針對 `publish_scan` 函數進行獨立驗證，確保將 SDK 的 `hq_t` 結構轉換為 ROS 2 `LaserScan` 訊息的過程中，所有的時間戳、座標系、數學轉換 (CW to CCW) 與陣列映射邏輯皆完全正確。

### 1.2.1 基礎格式與標頭

### 1.2.1.1 Basic 訊息頭與欄位賦值正確性
*   **測項名稱**：`PublishBasicFormatAndHeaders`

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 構造 10 個連續的模擬掃描點 (硬體角度 0-90 度)。<br>呼叫 `publish_scan`。 | 1. `frame_id` 與輸入字串相符。<br>2. `ranges` 長度為 10。<br>3. ROS 角度計算正確 (0度變PI, 90度變PI/2)。 | 確保基礎打包邏輯與角度系轉換 (Hardware CW -> ROS CCW) 數學正確。 |

### 1.2.2 距離資料映射與反轉

### 1.2.2.1 Inverted 參數為 true 時的資料反轉邏輯
*   **測項名稱**：`PublishInversionLogic`
*   **說明**：驗證當 `inverted=true` 時，陣列資料的順序是否正確。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 構造模擬資料，設定第一點距離為 0。<br>傳入 `inverted=true`。 | 發布的 `ranges[0]` 為 `infinity`，`ranges[9]` 正常。 | 確保順向映射邏輯正確，且距離 0 被正確處理為無限大。 |

### 1.2.2.2 Inverted 參數為 false 時的資料正常邏輯
*   **測項名稱**：`PublishNormalLogic`
*   **說明**：驗證當 `inverted=false` 時，陣列資料的反向寫入邏輯。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 構造模擬資料，設定第一點距離為 0。<br>傳入 `inverted=false`。 | 發布的 `ranges[9]` 為 `infinity`，`ranges[0]` 正常. | 確保反向映射邏輯 (CCW) 正確運作。 |

### 1.2.3 異常資料處理

### 1.2.3.1 傳入空資料時的防禦邏輯
*   **測項名稱**：`PublishEmptyData`

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 傳入空 `vector` 或指標長度為 0 給 `publish_scan`。 | 函數提前返回，不發布任何訊息。 | 防止除以零 (計算 increment 時) 或陣列越界。 |

### 1.2.4 角度回繞補償驗證

### 1.2.4.1 觸發 publish_scan 內部的回繞邏輯
*   **測項名稱**：`PublishWrapAroundLogic`
*   **說明**：驗證當硬體掃描角度跨越 0 度（導致 ROS 角度計算出現 min > max）時，內部的補償機制。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 構造跨越 0 度的硬體掃描點 (如 350-10 度)。 | `angle_min` 自動減去 2*PI，確保 `angle_min < angle_max`。 | 確保 ROS LaserScan 訊息的角度單調性符合規範。 |

---

### 1.3 白箱參數驗證 (Filter Node 專屬)
*   **測試檔名稱**：`test_sllidar_node_filter_startup_and_params.cpp`
*   **測試目標**：驗證節點參數的預設值、讀取機制以及邊界值的正規化邏輯。

### 1.3.1 節點基礎行為與參數初始化

### 1.3.1.1 預設參數狀態驗證
*   **測項名稱**：`ConstructorInitializesDefaults`
*   **說明**：驗證 `SLlidarNode` 實例化後，內部的角度範圍與過濾標誌是否具備正確的初始值。

**sllidar_node_filter**
| 測試動作 / 輸入資料 | 預期結果 (內部狀態) | 驗證重點 |
| :--- | :--- | :--- |
| 呼叫預設建構子 | `tcp_port`=20108<br>`udp_port`=8089<br>`serial_baudrate`=115200<br>`inverted`=false<br>`angle_min_`=0.0 (Rad)<br>`angle_max_`=2*PI (Rad)<br>`angle_filter_inverted_`=false | 確保預設行為為全範圍掃描。 |

### 1.3.1.2 驗證 init_param() 執行後的邏輯預設值
*   **測項名稱**：`InitParamLogicalDefaults`
*   **說明**：驗證在呼叫 `init_param` 後，各項硬體通訊參數（IP、Port、波特率等）是否被賦予正確的預設值。

**sllidar_node_filter**
| 測試動作 / 輸入資料 | 預期結果 (部分關鍵變數) | 驗證重點 |
| :--- | :--- | :--- |
| 呼叫 `init_param()` | `channel_type`="serial"<br>`tcp_ip`="192.168.0.7"<br>`tcp_port`=20108<br>`udp_ip`="192.168.11.2"<br>`udp_port`=8089<br>`serial_port`="/dev/ttyUSB0"<br>`serial_baudrate`=1000000<br>`frame_id`="laser_frame"<br>`inverted`=false<br>`angle_compensate`=false<br>`scan_frequency`=10.0<br>`angle_min`=0.0 (Deg)<br>`angle_max`=0.0 (Deg)<br>`angle_filter_inverted_`=false | 確保 initialization 流程能正確補齊邏輯預設值<br>預設的 360.0 度經過 normalize_angle_positive 會變成 0.0 度，故`angle_max`是 0.0 度 |


### 1.3.1.3 自定義 frame_id 讀取驗證
*   **測項名稱**：`ParameterReadFrameId`
*   **說明**：驗證節點能正確從 ROS 參數中讀取 `frame_id`。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `declare_parameter("frame_id", "test_laser")` | 內部 `frame_id` 變數為 `"test_laser"`。 | 驗證基礎參數讀取。 |

### 1.3.2 參數正規化功能驗證 

### 1.3.2.1 角度參數完整範圍正規化驗證 (sllidar_node_filter only)
*   **測項名稱**：`ParameterFullRangeNormalization`
*   **說明**：驗證節點在接收 `angle_min_degrees` 和 `angle_max_degrees` 參數時，其內部的正規化邏輯 (`normalize_angle_positive` 函式) 能正確地將任何角度輸入（包括大於 360 度或負值）轉換至 `[0, 360)` 的標準區間內。

| 測試動作 / 輸入資料 | 預期結果 (正規化後數值) | 驗證重點 |
| :--- | :--- | :--- |
| 1. `angle_min_degrees` = 720.0 | `angle_min_` 對應 0.0 Deg | 處理 > 360 度之正向回繞 |
| 2. `angle_max_degrees` = -450.0 | `angle_max_` 對應 270.0 Deg | 處理負向回繞 |
| 3. `angle_min_degrees` = -200.0 | `angle_min_` 對應 160.0 Deg | 處理負向區間 |
| 4. `angle_max_degrees` = 390.0 | `angle_max_` 對應 30.0 Deg | 處理 > 360 度之溢位 |

### 1.3.3 覆蓋率與多路徑驗證

### 1.3.3.1 不同 channel_type 之參數讀取覆蓋
*   **測項名稱**：`InitParamCoverage`
*   **說明**：透過注入不同的 `channel_type` 參數，強迫 `init_param` 走入不同的邏輯分支（如 serial 與 udp）。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 注入 `channel_type:="udp"` 且 `scan_frequency:=20.0` | 內部對應變數正確更新。 | 驗證不同通訊模式下的參數初始化分支，提升測試覆蓋率。 |

---

### 1.4 白箱動態角度過濾驗證
*   **測試檔名稱**：`test_sllidar_node_filter_angle_filtering_logic.cpp`
*   **測試目標**：針對 `sllidar_node_filter.cpp` 核心的動態角度過濾演算法進行精確驗證，涵蓋標準區間、環繞區間與邏輯反轉等邊界場景。

### 1.4.1 標準區間過濾

### 1.4.1.1 標準順向區間過濾 (90-180度)
*   **測項名稱**：`StandardFiltering_90_180`
*   **說明**：設定一個標準的角度範圍，驗證節點是否能精確裁切掉範圍外的數據。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `angle_min_degrees:=90.0`<br>`angle_max_degrees:=180.0` | 攔截到的 `/scan` 訊息中，所有數據點的角度都落在 `[90, 180]` 度區間內。 | 基礎過濾演算法的正確性。 |

### 1.4.1.2 標準順向區間反轉過濾
*   **測項名稱**：`StandardFilteringInverted_90_180`
*   **說明**：設定與前一測項相同的角度範圍，但啟用反轉邏輯。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `angle_min_degrees:=90.0`<br>`angle_max_degrees:=180.0`<br>`angle_filter_inverted:=true` | 攔截到的 `/scan` 訊息中，所有數據點的角度都落在 `[0, 90)` 或 `(180, 360)` 度區間內。 | 驗證 `angle_filter_inverted` 參數能正確反轉過濾條件。 |

### 1.4.2 環繞區間過濾 (Wrap-around)

### 1.4.2.1 環繞區間過濾 (300-60度)
*   **測項名稱**：`WraparoundFiltering_300_60`
*   **說明**：設定一個跨越 0 度的角度範圍，此為演算法中最容易出錯的邊界情況。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `angle_min_degrees:=300.0`<br>`angle_max_degrees:=60.0` | 攔截到的 `/scan` 訊息中，所有數據點的角度都落在 `[300, 360)` 或 `[0, 60]` 度區間內。 | 驗證演算法能正確處理角度的週期性，並過濾跨越 0 度的區間。 |

### 1.4.2.2 環繞區間反轉過濾
*   **測項名稱**：`WraparoundFilteringInverted_300_60`
*   **說明**：設定與前一測項相同的環繞區間，但啟用反轉邏輯。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `angle_min_degrees:=300.0`<br>`angle_max_degrees:=60.0`<br>`angle_filter_inverted:=true` | 攔截到的 `/scan` 訊息中，所有數據點的角度都落在 `(60, 300)` 度區間內。 | 確保反轉邏輯在環繞場景下同樣適用。 |

### 1.4.3 動態參數重配置驗證

### 1.4.3.1 執行中動態縮小過濾範圍
*   **測項名稱**：`DynamicReconfigureRange`
*   **說明**：在節點運行過程中，透過 ROS 2 參數服務動態修改過濾範圍，並驗證其是否立即生效。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 1. 節點以預設全範圍 (0-360) 啟動。<br>2. 運行中，使用 `on_parameter_event` 將 `angle_max_degrees` 設為 `90.0`。 | 1. 初始時，`/scan` 包含 360 度數據。<br>2. 設定參數後，後續的 `/scan` 訊息中，所有數據點的角度都落在 `[0, 90]` 度區間內。 | 驗證節點能正確監聽並應用運行中的參數變更。 |

### 1.4.3.2 執行中動態反轉過濾邏輯
*   **測項名稱**：`DynamicReconfigureInversion`
*   **說明**：在節點運行過程中，動態改變 `angle_filter_inverted` 參數。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 1. 節點以 `angle_max_degrees:=90.0` 啟動。<br>2. 運行中，使用 `on_parameter_event` 將 `angle_filter_inverted` 設為 `true`。 | 1. 初始時，數據點角度在 `[0, 90]` 度。<br>2. 設定參數後，後續數據點角度變為 `(90, 360)` 度。 | 確保布林型別的動態參數也能被正確處理。 |

---

### 1.5 馬達控制服務驗證 (Filter Node 專屬)
*   **測試檔名稱**：`test_sllidar_node_filter_motor_services.cpp`
*   **測試目標**：驗證雷達馬達的啟動與停止服務，確保 ROS 2 Service 正確映射至 SDK 驅動呼叫，且具備防禦機制。

### 1.5.1 服務邏輯與驅動互動 (白箱)

### 1.5.1.1 馬達停止指令轉發測試
*   **測項名稱**：`MotorControlStopServiceLogic`
*   **說明**：調用 `stop_motor` 服務處理函數，驗證其是否正確調用了驅動程式的 `setMotorSpeed(0)`。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 調用 `stop_motor()` 服務回呼 | `MockNodeDriver` 收到 `setMotorSpeed(0)` 調用 | 驗證從 ROS 服務到 SDK 驅動的停止調用鏈。 |

### 1.5.1.2 馬達啟動指令轉發測試
*   **測項名稱**：`MotorControlStartServiceLogic`
*   **說明**：調用 `start_motor` 服務處理函數，驗證其是否正確調用了驅動程式的 `startScan`。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 調用 `start_motor()` 服務回呼 | `MockNodeDriver` 收到 `startScan()` 調用 | 驗證從 ROS 服務到 SDK 驅動的啟動調用鏈。 |

### 1.5.2 馬達控制服務防禦 (白箱)

### 1.5.2.1 連線前調用服務防禦
*   **測項名稱**：`ServiceCallBeforeConnectFails`
*   **說明**：在節點未成功連接到 Lidar 之前，服務調用會被安全地拒絕或特殊處理。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 設置 `mock_drv->is_connected_mock = false;`。<br>調用 `start_motor()` 與 `stop_motor()`。 | `start_motor` 回傳 `false`；<br>`stop_motor` 回傳 `true`。 | 確保未連線時不執行啟動指令，但停止指令為確保安全維持回傳成功。 |

### 1.5.2.2 馬達啟動設定速度失敗防禦
*   **測項名稱**：`StartMotorSetSpeedFails`
*   **說明**：模擬 SDK `setMotorSpeed` 呼叫失敗的情況。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `set_motor_speed_result = FAIL` | `start_motor` 回傳 `false` | 驗證服務對 SDK 呼叫結果的攔截能力。 |

### 1.5.2.3 馬達啟動掃描指令失敗分支
*   **測項名稱**：`StartMotorStartScanFails`
*   **說明**：模擬 SDK `startScan` 呼叫失敗的情況（根據當前實作，此失敗不會導致服務回傳 false）。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `start_scan_result = FAIL` | `start_motor` 依然回傳 `true` | 確認當前邏輯下的容錯行為與分支覆蓋。 |

---

### 1.6 客戶端輸出行為驗證 (sllidar_client)
*   **測試檔名稱**：`test_sllidar_client_logic.launch.py`
*   **測試目標**：透過監聽 `/rosout` 驗證 `sllidar_client` 節點在接收到雷達數據時的正確反應。
*   **實作備註 (CRITICAL)**：
    由於 `sllidar_client.cpp` 使用標準 C 語言的 `printf` 而非 `RCLCPP_INFO` 進行輸出，其日誌不會發布至 `/rosout` 主題。<br>
    此外，`printf` 在自動化測試環境中具備「全緩衝 (Full Buffering)」特性，日誌僅在節點關閉 (flush) 時才會完整釋放。<br>
    因此，本測項採用 **「Python 注入數據 + 關閉後驗證日誌」** 的特殊策略。

### 1.6.1 客戶端日誌輸出驗證

### 1.6.1.1 接收掃描訊息之輸出驗證
*   **測項名稱**：`test_exit_codes_and_output`
*   **說明**：透過 Python 模擬發布 `/scan` 訊息後關閉節點，並在 `post_shutdown` 階段攔截已刷新的 `stdout`。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| Python 發布 `frame_id:="test_client_frame_999"` | `stdout` 攔截到 "I heard a laser scan test_client_frame_999" | 驗證 Subscriber 邏輯。 |

---

### 1.7 啟動參數防禦性黑箱驗證
*   **測試檔名稱**：`test_sllidar_node_filter_startup_robustness.launch.py`
*   **測試目標**：驗證節點在面對無效硬體通訊參數與不合法掃描模式時的報錯與防禦能力。

### 1.7.1 通訊參數邊界驗證

### 1.7.1.1 無效 channel_type 防禦
*   **測項名稱**：`InvalidChannelTypeFails`
*   **說明**：驗證對 `channel_type` 參數的枚舉值檢查。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `{'channel_type': 'invalid_type'}` | 退出碼符合預期 (0, 1, -2) | 驗證節點面對無效通訊類型時不會導致系統性崩潰。 |

### 1.7.1.2 無效 serial_port 防禦
*   **測項名稱**：`NonExistentSerialPortFails`
*   **說明**：驗證當指定的硬體設備不存在時的錯誤處理。

| 輸入參數 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| `{'channel_type': 'serial'}`<br>`{'serial_port': '/dev/non_existent_port'}` | 退出碼符合預期 (0, 1, -2) | 驗證節點能處理底層 SDK 連線失敗並安全終止。 |
---
---

### 1.8 白箱掃描迴圈驗證 (work_loop)
*   **測試檔名稱**：`test_sllidar_node_filter_work_loop.cpp`
*   **測試目標**：驗證 `work_loop()` 函數是否能成功抓取、處理並發布掃描數據，並能正確地被 `need_exit` 旗標停止。
*   **測項名稱**：`WorkLoopProcessesAndPublishes`
*   **說明**：模擬 Lidar 提供多個掃描數據迴圈，驗證 node 能正確處理並發布相應數量的 `LaserScan` 訊息。

| 測試動作 / 輸入資料 | 預期結果 | 驗證重點 |
| :--- | :--- | :--- |
| 1. 設定 `mock_drv->scan_loop_count = 3`。<br>2. 在獨立執行緒中運行 `node->work_loop()`。<br>3. 等待 `/scan` 訊息被訂閱者接收。<br>4. 設定 `need_exit = true` 並 `join` 執行緒。 | 1. 成功接收到 3 個 `LaserScan` 訊息。<br>2. `work_loop()` 執行緒正常終止。 | 驗證主迴圈的數據流、處理邏輯和安全退出機制。 |

---
---


## 測試報告

## 1. 測試結果
- [Azure DevOps 測試結果報告](https://dev.azure.com/AI-BU/ROBOTICS/_testManagement/runs?runId=148&_a=runSummary)

## 2. 測試日誌
- 測試輸出日誌: 位於 `test/report/Test_Result/Failed_Test_Logs/` (若全數通過則無此目錄)

## 3. 測試覆蓋率報告
- **摘要報告**: [Summary.md](report/Test_Result/Coverage_Reports/report_out/Summary.md)
- **完整網頁報告**: [index.html](report/Test_Result/Coverage_Reports/index.html)
Result/Coverage_Reports/index.html)