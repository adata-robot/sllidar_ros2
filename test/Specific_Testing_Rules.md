# sllidar_ros2 專屬測試規範 (Project-Specific Rules)

本文件為 `sllidar_ros2` 專案專屬的測試與驗證規範。
⚠️ **開發前請注意：本專案之測試開發，必須優先遵守 [通用測試規範 (General_Testing_Rules.md)](General_Testing_Rules.md) 中的所有核心原則與 SOP。**

以下條文乃是將通用規範應用於本專案「硬體驅動與資料過濾」特性時，所延伸出的具體業務邏輯限制與檢核重點。

---

## 1. 專屬開發與驗證依據
*   **基準文件**：本專案的唯一開發依據為 `sllidar_ros2.md`。所有的 ROS 參數命名、Topic 結構與數值邊界皆以此為準。
*   **專屬基準文件補齊規範 (Project-Specific Missing Spec SOP)**：若未來需要擴充或重構且缺乏文件更新時，除了通用規範的 I/O 盤點外，**必須額外針對雷達掃描模式 (Scan Mode) 與 SDK 的互動進行逆向工程**：
    1.  **掃描模式逆向**：必須追蹤 `sllidar_node.cpp` 中 `startScan` 與 `getAllSupportedScanModes` 的相關邏輯，釐清不同 `scan_mode` 字串參數對雷達點雲密度、掃描頻率與最大距離的影響，並將這些模式的具體效果記錄於開發文件中。
    2.  **硬體邊界擷取**：必須審查 SDK 回傳錯誤碼的處理路徑，將可能導致節點初始化失敗或運行中斷的硬體狀態 (如 `SL_LIDAR_STATUS_ERROR`) 轉換為 `Specific_Testing_Rules.md` 中的「致命風險攔截測項」。

## 2. 核心模組測試門檻
*   針對本專案的核心邏輯模組，特別是 `sllidar_node_filter.cpp`，因其負責核心的**角度過濾演算法**與**動態參數重配置**，且不涉及複雜的狀態機，測試重點應放在演算法的精確性與邊界處理上。

## 3. 核心演算法驗證：動態角度過濾
*   本專案的 `sllidar_node_filter` 核心功能為動態角度過濾，其演算法的正確性是測試的最高優先級。
*   **環繞場景強制性 (Wrap-around Scenario Mandatory)**：測試案例**必須**包含 `angle_min_degrees` 大於 `angle_max_degrees` 的場景（例如 min=300, max=60）。這是為了驗證過濾器能否正確處理跨越 0 度線的區域。
*   **反轉邏輯強制性 (Inverted Logic Mandatory)**：測試案例**必須**包含 `angle_filter_inverted` 設為 `true` 的場景，以確保「裁切區塊」與「保留區塊」的邏輯可以被正確反轉。
*   **動態更新驗證**：測試必須驗證在節點運行中，透過 ROS 2 參數服務 (`ros2 param set`) 動態調整上述三個濾波參數時，發布的 `/scan` 主題能**即時**且**精確**地反映出新的裁切範圍。

## 4. 硬體介面與通訊層防禦
*   本專案節點的穩定性高度依賴與硬體或網路的通訊。
*   **無效通訊參數防禦**：組件測試**必須**包含節點在給定無效通訊參數（例如：不存在的序列埠 `/dev/non_existent_port`、無法連線的 IP 位址）時的啟動行為。預期節點應初始化失敗並輸出清晰的錯誤日誌，而非崩潰或無回應。
*   **服務調用時機**：測試案例需驗證，在與雷達成功建立連線**之前**調用 `start_motor` 或 `stop_motor` 服務，節點應回傳失敗或無效，而不是嘗試向空指針或未初始化的驅動對象發送指令。

## 5. LaserScan 訊息完整性驗證
*   驗證 `/scan` 主題時，除點雲數據外，訊息的 header 與元數據也必須符合規格。
*   **座標系驗證 (`frame_id`)**：測試必須確認 `/scan` 訊息中的 `header.frame_id` 與啟動時傳入的 `frame_id` 參數一致。
*   **角度範圍驗證**：經過濾後的 `/scan` 訊息，其 `angle_min`, `angle_max` 欄位應能大致對應過濾參數（考慮到硬體實際掃描點的分佈）。
*   **時間戳驗證**：`header.stamp` 應為合理的當前時間，`scan_time` 與 `time_increment` 應為正值。
