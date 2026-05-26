# ROS 2 通用測試、開發與報告生成規範 (General Testing Rules)

本文件整合了測試開發的核心原則、操作限制、技術架構以及文件生成之標準作業程序 (SOP)。未來針對任何 ROS 2 套件進行測試開發時，**必須嚴格遵守此規範**，以確保測試品質與文件完整度的高度一致。

---

## 1. 核心開發原則與限制 (Core Principles & Constraints)

### 1.1 唯一開發依據 (Source of Truth)
*   **基準文件**：所有的測項設計、邊界值、Topic/Service 介面定義，**必須絕對遵照該套件的「開發文件」**（如 `package_name.md` 或 `README.md`）。
*   **基準文件補齊 SOP (Missing Specification SOP)**：若專案缺乏清晰的開發文件，**禁止直接透過臆測進行測試開發**。必須先執行以下逆向工程 (Reverse Engineering) 步驟，生成或補齊開發文件，並經由審查確認後，方可進入測試開發階段：
    1.  **介面盤點 (Interface Inventory)**：掃描所有 `.msg`, `.srv`, `.action` 定義，以及源碼中 `create_publisher`, `create_subscription`, `create_service` 的宣告，建立完整的 I/O 表格。
    2.  **參數解析 (Parameter Extraction)**：盤點節點宣告的所有 ROS Parameters，包含其預設值、型別與動態重配置 (Dynamic Reconfigure) 的範圍限制。
    3.  **邏輯架構圖 (Architecture Mapping)**：透過追蹤 Callback 函數與主要資料流，繪製節點內部的資料流向與核心狀態機 (State Machine)。
*   **整合測試觸發條件**：一般開發情境下，優先建立「單元測試」與「組件測試」。**唯有當該套件具備明確的手動測試指南時**，才可依據該指南之邏輯開發對應之整合測試案例。
*   **需求追蹤 (Traceability)**：若開發文件具備章節編號，測試案例或 `Test_Details.md` 之表格，應盡可能標註對應之開發文件章節索引，確保「規格更新、測試必更新」之連動性。
*   **禁止行為**：嚴禁自行想像或發生開發文件中未定義的邏輯。測試程式碼應被視為開發文件規格的具體實踐。

### 1.1.1 規格衝突處理原則 (Conflict Resolution Protocol)
當「開發文件」與「原碼實際運作邏輯」發生衝突時（例如文件指明依賴 `/cmd_vel` 但程式碼實際訂閱 `/plan`）：
1.  **測試基準**：必須暫時以「**原碼當前實際運作行為**」作為建立測試與驗證的基準，因為程式碼決定了系統當下的現實。
2.  **強制通報**：發現此類衝突時，嚴禁 AI 代理擅自修改原碼去迎合文件，或默默修改測試去迎合原碼。必須在測試報告 (`Test_Report_Analysis.md`) 或專屬規範 (`Specific_Testing_Rules.md`) 中，明確立項為 **[規格衝突風險 (Spec-Code Conflict Risk)]**，並具體列出矛盾的行號與文件段落，交由人類開發者決策。

### 1.2 目標環境與框架相容性 (Environment & Framework Compatibility)
*   **ROS 2 Humble 強制性**：本專案之所有測試框架（包含 `launch_testing`, `pytest`, `ament_cmake_gtest` 等）**必須嚴格相容於 ROS 2 Humble 版本**。嚴禁使用僅在後續版本（如 Iron, Jazzy）才支援的語法或模組屬性（例如：避免使用 `launch_testing.Markers`，改用繼承 `unittest.TestCase` 之標準作法）。

### 1.3 可測試性設計建議 (Design for Testability Recommendation)
*   **節點程式庫化 (Node as Library)**：為支援深度的邏輯驗證（如 2.1.2 節所述之白箱測試），**強烈建議開發者將 Node 邏輯封裝為 C++ Library**。雖然測試人員不應主動修改 `src/` 下的節點架構，但此架構是實施白箱測試的前置必要條件。若套件僅提供單一執行檔且未暴露核心類別，組件測試將僅限於黑箱行程測試。

### 1.4 專屬規範之建立與衍生 SOP (Project-Specific Rules Generation)
通用規範僅提供測試底線。針對任何一個新的或缺乏文件的套件，在完成「基準文件補齊 (1.1)」後，開發/測試人員（或 AI 代理）**必須根據套件的架構特性，推導並建立該套件專屬的 `Specific_Testing_Rules.md`**，以此指導高深度的組件測試開發：
1.  **狀態機與快取分析 (Statefulness Analysis)**：若發現該套件會將訂閱/服務的資料暫存於類別成員中（具有記憶性），必須在 `Specific_Testing_Rules.md` 制定「狀態持久性 (State Persistence)」與「循序累加」的必測規範。
2.  **資料解析器分析 (Parser Vulnerability Analysis)**：若套件大量依賴字串解析（如 `nlohmann::json`, XML, 自定義 String Tokenizer），必須在 `Specific_Testing_Rules.md` 中強制要求建立「崩潰隔離防禦測項」，包含但不限於：缺項防禦、型別錯亂防禦、以及陣列越界防禦。
3.  **核心演算法辨識 (Domain Algorithm Mapping)**：若存在 1 對多（廣播）、多對多（映射）或特殊的數學轉換（如運動學計算），必須在 `Specific_Testing_Rules.md` 獨立列出其測試重點，防堵轉換邏輯錯誤。
4.  **硬體/安全邊界擷取 (Hardware Boundary Extraction)**：逆向工程過程中若發現對數值的隱性限制（如強轉型為 `uint8_t`，或限定頻率不可為 0），必須將其升級為 `Specific_Testing_Rules.md` 中的「致命風險 (CRITICAL) 攔截測項」。
5.  **同質性模組測試優化 (Homogeneous Module Strategy)**：
    *   **定義**：若專案內存在多個邏輯高度重疊的模組（例如：`sllidar_node` 與 `sllidar_node_filter`），應選定一個功能最齊全的模組作為「主要測試目標 (Primary Target)」。
    *   **權重分配**：所有的邊界值防禦、SDK 異常模擬、以及複雜的內部邏輯，應集中在 Primary Target 中進行 90% 以上的高覆蓋率測試。
    *   **冒煙測試 (Smoke Test)**：其餘次要或重複性模組僅需保留基礎的啟動驗證、參數預設值確認、以及核心 Topic/Service 介面綁定測試（確保 Node 宣告正確）。
    *   **覆蓋率豁免**：次要模組之行覆蓋率可豁免於 90% 之限制，改以「整體專案平均覆蓋率」及「Primary Target 覆蓋率」作為品質判定基準。

### 1.5 現有測試之處理準則
*   **修復優先權**：若 Workspace 中已存在會執行失敗的測試檔，**必須優先將其修復至可正確執行之狀態**，絕對不可直接略過或刪除。
*   **冗餘判定與歸檔**：在確保測試可正確執行後，方可探討其是否為冗餘測試。若判定為冗餘，**應將其移動至 `template/` 目錄中作為未來參考**，嚴禁直接刪除原始測試代碼。

### 1.6 零侵入性原則 (Zero Intrusion)
*   **程式碼保護**：**絕對禁止修改** `src/` 或 `include/` 目錄下的任何原始碼 (`.cpp`) 與標頭檔 (`.hpp`)。
*   **准許範圍**：僅允許修改 `test/` 目錄內容以及必要的構建配置（如 `CMakeLists.txt`, `setup.py`, `package.xml`）。

### 1.7 語言與語境一致性 (Language Consistency)
*   **文檔與註解**：本專案之測試程式碼註解以及產出之所有報告 (`Test_Details.md`, `Test_Report_Analysis.md`)，**預設皆須以繁體中文撰寫**，以統一開發團隊之閱讀體驗。
*   **程式輸出與斷言**：為確保與 CI 系統、日誌分析工具及底層框架的相容性，所有的錯誤提示字串（包含 `ASSERT`/`EXPECT` 的輸出）**必須以英文撰寫**。

### 1.8 執行與驗證
*   **手動執行**：AI 代理不負責執行測試。測試者會手動以 `colcon test` 獨立且重複執行。
*   **重現性**：測試結果必須 100% 可重現，且測項之間應具備獨立執行能力，不應受執行順序影響。
*   **通訊就緒握手 (Communication Readiness Handshake)**：
    *   **背景**：由於 ROS 2 (DDS) 之發現機制存在延遲，僅檢查「訂閱者數量」無法保證首筆訊息能被正確接收。
    *   **規範**：在進入正式測試邏輯前，測試腳本應持續發布「中性/安全指令」，直到真正接收到受測單元 (DUT) 的第一筆 Topic 或 Service 回饋。此機制可確保 DDS 通路完全暢通，顯著降低 CI 環境下的隨機失敗率 (Flakiness)。

### 1.9 AI 協作與工具執行防呆指引 (AI Agent Execution Guidelines)
為防止 AI 在高強度對話中產生幻覺或工具操作失誤，任何參與本專案測試開發的 AI Agent，必須嚴格遵守以下執行生命週期：
1.  **行動前核准制 (Pre-action Approval)**：在執行任何檔案寫入 (`write_file`) 或替換 (`replace`) 之前，AI 必須先詳細說明其「解讀、思路與預計執行的精確步驟」，待人類使用者明確核准後，方可執行。
2.  **防幻覺舉證 (Evidence-based Reasoning)**：AI 提出的任何架構分析、測項設計或 Bug 指控，必須附帶具體的「檔案路徑」與「程式碼行號」。無法給出行號的推論視為幻覺，必須捨棄。
3.  **小範圍替換與驗證 (Surgical Edit & Verification)**：
    *   使用工具修改檔案時，避免大範圍的取代。應鎖定特定函式或段落進行小範圍的精確修改。
    *   **強制覆核**：由於系統環境可能阻擋工具執行，或因正則匹配失敗導致未實際寫入，AI 在呼叫修改工具後，**必須立即使用 `read_file` 或 `grep_search` 重新讀取該檔案片段**，確認修改已確實生效。若發現未生效，應重新檢視 `old_string` 的精確度再試一次。

---

## 2. 測試架構與實作規範 (Architecture & Implementation)

### 2.1 測試分類準則
*   **單元測試 (`test/unit/`)**：針對底層類別、演算法進行純 C++ 驗證。**嚴禁啟動 ROS 2 節點**。
*   **組件測試 (`test/component/`)**：針對單一 Node 的行為驗證。根據複雜度與測試深度需求，分為「黑箱行程」與「白箱類別」兩種實作型態，詳見 2.1.2 節。
*   **整合測試 (`test/integration/`)**：針對多節點交互、Timer 頻率、非同步狀態保持進行驗證。使用 `pytest`。

#### 2.1.2 組件測試開發策略與型態選型 (Strategy & Methodology Selection)

組件測試開發必須遵循**「黑箱優先、白箱補足」**的層次化策略，嚴禁不分青紅皂白地直接採用白箱測試。

1.  **首選策略：黑箱行程測試 (Black-Box Process Testing)**
    *   **優先權**：**最高 (Primary)**。所有測試開發必須以此為起點。
    *   **開發目標**：
        1.  **I/O 契約驗證**：確實取得 Node 的輸入（Topic/Service/Param）與輸出關係，確保其完全對齊開發文件之規範。
        2.  **異常漏洞檢測**：針對輸入格式（如 JSON 欄位缺失、非法數值、陣列越界）進行大量的魯棒性測試。
    *   **實作方式**：使用 `launch_testing` 在獨立 OS 行程中拉起 Node。
    *   **優點**：真實性高、具備崩潰隔離能力（One Crash, One File）、驗證對外通訊協議的完整性。
    *   **缺點**：無法存取內部私有變數，依賴非同步通訊導致執行效率相對較慢。
    *   **適用對象**：協議轉換器、邊際閘道器、以及所有需要驗證對外介面強健性的模組。

2.  **輔助策略：白箱類別測試 (White-Box Class Testing)**
    *   **優先權**：**次要 (Supplementary)**。僅在黑箱測試無法達成目標時使用。
    *   **開發目標**：
        1.  **補足覆蓋率死角**：針對黑箱測試無法觸發的內部防禦分支（如第三方庫 Exception Catch 區塊）進行強制覆蓋。
        2.  **內部邏輯與演算法驗證**：針對複雜數學計算、內部狀態機變化進行精確驗證。
        3.  **依賴模擬 (Mocking)**：針對沒有提供 Mock 工具的第三方套件，或是難以重現的硬體錯誤，透過 Wrapper 或標頭檔注入技術進行模擬，且**嚴禁修改原始碼**。
    *   **實作方式**：被測 Node 活在 GTest 主行程中（透過 Library 連結），使用 `access_private.hpp` 存取成員。
    *   **缺點**：發生 Segmentation Fault 會導致整個測試程式異常中斷。
    *   **強制要求**：若預期某段邏輯會導致崩潰（如 Robust 測試），**必須**使用 GTest 的 `ASSERT_DEATH` 語法進行隔離保護。
    *   **適用對象**：導航演算法、複雜決策邏輯、或具有高度隔離難度的內部組件。

#### 2.1.3 異常漏洞測試之診斷本質與例外攔截 (Diagnostic Nature & Exception Interception)
異常測試（Robustness Tests）的重點在於驗證程式是否具備正確的「攔截邏輯」，而非單純測試程式會不會崩潰。
1.  **預期例外攔截 (Expected Exception Handling)**：針對非法的邊界輸入（如型別錯誤、非法 JSON），測試檔必須使用框架提供的例外斷言（如 Python 的 `pytest.raises` 或 GTest 的 `EXPECT_THROW`）來確認原碼是否**主動拋出並攔截了特定異常**。成功攔截即代表測試通過（綠燈）。
2.  **存活狀態之功能性複驗 (Functional Liveness Re-verification)**：
    *   **背景**：部分節點雖然攔截了例外 (try-except)，但可能因為內部狀態未清理而陷入死鎖或殭屍狀態。
    *   **規範**：針對攔截異常的測項，在注入毒性資料後，**必須**緊接著執行一項「基準功能測項」。若節點雖未崩潰但無法處理後續正常訊息，該魯棒性測試應判定為「失敗」。
3.  **未攔截的失效診斷 (Failed Interception Diagnostics)**：若原碼未能拋出預期異常（即測試紅燈，代表程式可能默默吃掉錯誤或直接崩潰），測試必須進一步採集證據：
    *   **崩潰特徵紀錄**：測試必須捕捉並紀錄節點崩潰時的 `stderr` 報錯訊息 (如 `JSONDecodeError`, `KeyError`)。
    *   **錯誤日誌驗證**：檢查節點是否有透過 `RCLCPP_ERROR` 或 `get_logger().error` 送出對應的錯誤訊息字串。
    *   **行為洩漏驗證**：檢查是否誤發了不合法的 Topic 訊息或 Service 響應。例如，若注入非法資料導致節點發出格式錯誤的硬體指令，這屬於「安全性洩漏」。
*   **開發建議轉化 (Actionable Feedback)**：所有的失敗測項，最終必須在 `Test_Report_Analysis.md` 中轉換為具體的開發修復建議（如：建議補上特定欄位之長度檢查、加入關鍵解析區塊之異常捕獲）。

### 2.2 程式碼品質與最低門檻 (Quality Gate)

測試品質門檻必須根據「專案特性」與「測試開發成本 (ROI)」動態調整，而非僵化的單一指標。

*   **行覆蓋率 (Line Coverage)**：
    1.  **業務邏輯/協議轉換類**（如 `lower_computer_ccu`）：行覆蓋率原則上不得低於 **90%**。
    2.  **演算法/空間轉換類**（如 `ira_laser_tools`）：行覆蓋率目標設定為 **80% ~ 85%**。
    3.  **硬體驅動封裝類**（如 `sllidar_ros2`）：行覆蓋率目標設定為 **60% ~ 80%**，應專注於核心數據流而非難以重現的驅動報錯。
    4.  **Python 子行程豁換條款 (Technical Limitation Exemption)**：
        *   **情境**：在 ROS 2 Python 套件中（使用 `ament_python` 建置），若使用 `launch_testing` 於獨立行程啟動節點，受限於 `coverage.py` 難以跨行程自動合併數據，源碼覆蓋率常顯示為 0%。
        *   **準則**：若該節點屬「薄層封裝 (Thin Wrapper)」或「純資料轉發」性質，且黑箱測試已達成 100% 通過，**允許該套件豁免行覆蓋率限制**。
        *   **義務**：開發者必須在 `Specific_Testing_Rules.md` 中明確標註此豁免，並在測試報告中說明原因，不可無故缺交覆蓋率數據。
*   **分支覆蓋率 (Branch Coverage)**：雖然不強制要求達標百分比，但所有的測試分析報告**必須揭露**分支覆蓋率數據。針對安全性關鍵分支（Safety-Critical Branches），必須在 `Specific_Testing_Rules.md` 中獨立列出驗證計畫。
*   **註解強制性**：禁止刪除現有註解。新編寫的測試必須加上明確註解，說明測試意圖、邊界考量與測試原因。
*   **斷言訊息具體性 (Assertion Specificity)**：所有的 `ASSERT_*`、`EXPECT_*` 或 Python 的 `assert`，**嚴禁僅驗證 True/False 而不給理由**。斷言失敗時的輸出訊息必須高度具體，採用 **「預期 (Expected) vs 實際 (Actual)」** 的格式，並以英文撰寫。
    *   ❌ **錯誤寫法**：`assert speed == 0, "Speed is wrong"`
    *   ✅ **正確寫法**：`assert speed == 0.0, f"Error: Vehicle speed should be stopped on obstacle. Expected: 0.0, Actual: {speed}"`<br>
    此規範確保當 CI 測試失敗時，人類開發者能直接從日誌中看出邏輯偏差的幅度。

### 2.3 白箱測試之私有成員存取規範 (White-Box Access Standard)

為確保程式碼品質並避免破壞 C++ 記憶體佈局與 ODR (One Definition Rule)，本專案**嚴禁使用 `#define private public` 黑魔法**。針對必須存取私有變數或隱藏函式的情境，**唯一准許**的手段是使用「顯式樣板實例化 (Explicit Template Instantiation)」技術。

#### 2.3.1 核心機制：`access_private.hpp`
透過利用 C++ 標準允許的樣板實例化副作用，我們可以在不更動原始碼標頭檔的前提下，合法地取得私有成員的指標。

#### 2.3.2 操作標準程序 (SOP)
1.  **引入引擎**：在測試檔案中引入 `access_private.hpp`。
2.  **宣告存取標籤 (Tag)**：
    *   **變數**：`DECLARE_PRIVATE_MEMBER_ACCESSOR(Tag, Class, Type, MemberName)`
    *   **函式**：`DECLARE_PRIVATE_METHOD_ACCESSOR(Tag, Class, RetType, (Args...), MethodName)`
3.  **成員存取語法**：
    *   使用指標存取運算子：`node.get()->*Accessor<Tag>::ptr`
    *   呼叫私有函式：`(node.get()->*Accessor<Tag>::ptr)(arguments)`

#### 2.3.3 進階技巧：建構子宏注入 (Macro Injection)
若被測類別（如 `SLlidarNode`）未提供接收 `NodeOptions` 的建構子，導致無法在測試中注入參數，應在 `#include` 原始碼前使用宏替換基類建構子：
```cpp
static rclcpp::NodeOptions g_test_options;
#define Node(name) Node(name, g_test_options)
#include "../../src/target_node.cpp"
#undef Node
```
此方法允許在不改動源碼磁碟檔案的情況下，強行開啟 ROS 2 的參數覆蓋通道。

### 2.4 直接 `#include .cpp` (准許條件)
*   **准許範圍**：僅限於需要測試定義於 `.cpp` 內部匿名空間或靜態輔助函式的情境。
*   **衝突處理**：若 `.cpp` 中包含 `main` 函式，必須使用 `#define main main_disabled` 進行屏蔽，避免與 GTest 的 `main` 衝突。


### 2.5 測項完整性規範 (Test Completeness)
*   **嚴禁抽樣檢查**：在編寫測試腳本時，**絕對禁止**僅選取部分欄位進行「抽樣式」的驗證。
*   **全成員遍歷 (Exhaustive Member Verification)**：針對開發文件所定義的所有訊息成員 (Message Members)、服務參數 (Service Parameters) 或 API 欄位，測試案例必須確保**每一項**都至少在一個測試流程中被實際指派、轉發並精確驗證其數值正確性。
*   **狀態完整性驗證**：對於具備狀態保持功能的組件，必須透過全欄位的循序累加驗證，確保在更新某一成員時，其他所有已設定的成員依然保持正確，藉此達成 100% 的通訊協議完整性驗證。

#### 2.5.1 視覺與感測特徵標註之魯棒驗證規範 (Robust Visual & Sensor Attribute Verification)
*   **痛點說明**：在驗證節點產出的視覺化影像（如 `detections_image`）、點雲、或 3D 邊框中繪製的特徵與顏色時，**絕對禁止寫死特定的 $X, Y$ 像素座標或 3D 空間絕對坐標**。因為一旦測試輸入影像/數據存在旋轉、平移、尺度縮放（Affine Transform）或雜訊干擾，固定座標檢索即會失效。
*   **推薦寫法（色彩通道偏離檢索與幾何對比度分析模型）**：
    1.  **色彩通道偏離檢索**：若背景大致為單色/灰階拷貝（如 B=G=R），繪製上的特徵（如 BGR 紅、綠、黃、藍線）會具備極高的色彩特異性（非對稱通道）。測試端應遍歷 `cv::Mat` 像素並使用特異性通道偏置預檢（如紅色 $R > 200, G < 50, B < 50$）來動態檢索整張影像中是否「存在符合該色彩特徵的線條」，而非寫死固定座標。
    2.  **幾何特徵包絡檢索**：針對 3D 空間特徵，應計算特徵點與擬合幾何體的相對距離、包絡線或殘差（Residual），斷言其最大殘差小於特定物理容差（如 `EXPECT_NEAR` 容差 1e-4），使色彩與幾何驗證對任何空間變換均具備 100% 的數學魯棒性。

### 2.6 測試檔案隔離與命名規範 (File Isolation & Naming)
請將測試的節點名稱確實反映在測試檔名 (test_<node_name>_*.cpp/.py)

為了確保測試的獨立性並防止崩潰連鎖反應，必須遵守以下檔案切分原則：

1.  **目的性測試分離 (Seperated by testing purposes)**：
    *   **正常邏輯測試**：命名為 `test_<node_name>_logic.cpp`，存放符合規格說明的正常輸入與邊界測試。
    *   **異常漏洞測試**：命名為 `test_<node_name>_robustness.cpp`，存放不會直接導致崩潰但屬於異常輸入（如無效數值）的測試。

2.  **崩潰隔離原則 (One Crash, One File)**：
    *   **定義**：凡是預期會導致節點拋出 Exception、SIGABRT 或 Segfault 的測試場景（如 JSON 欄位缺失、陣列越界），**必須建立獨立的 C++ 測試檔與對應的 Launch 檔**。
    *   **目的**：確保單一測項的節點崩潰不會干擾其他測試流程，並能透過 CTest 精確捕捉該特定情境的失敗日誌。
    *   **範例**：`test_lc_msg_handler_missing_fields.cpp`、`test_lc_msg_handler_led_app_array_bounds.cpp`。

### 2.7 非 Topic 輸出之驗證規範 (Verification of Non-Topic Side Effects)
針對主要行為不是發布 ROS Topic，而是執行系統指令、寫入檔案或印出 Log 的節點（例如 Logger 或硬體配置管理工具），必須採用間接驗證策略：
1.  **日誌攔截與驗證 (Log Interception)**：整合測試必須具備攔截節點標準輸出 (stdout/stderr) 或 ROS 日誌流的能力，並驗證特定情境下是否產生了預期的 `RCLCPP_INFO`, `WARN`, `ERROR` 等級之關鍵字。
2.  **狀態與系統層驗證 (System State Verification)**：若節點行為涉及 OS 層級操作（如更改網路配置），應盡可能在測試環境中透過模擬 (Mocking) 系統 API 或是檢查 OS 狀態來確保指令被正確呼叫，避免測試寫死特定環境參數。

### 2.8 非同步通訊與生命週期管理進階規範 (Advanced Lifecycle & Comm.)

#### 2.8.1 [共通] 通訊可靠性與環境隔離
*   **心跳發送模式 (Heartbeat Mode)**：針對 Topic 類型 (Best-Effort) 的輸出驗證，必須實作 `while` 迴圈持續發布相同之模擬訊號，直到監聽器捕獲到預期回應。此作法可消除 DDS 發現延遲導致的訊息遺失。
*   **命名空間沙盒 (Namespace Sandbox)**：凡涉及破壞性注入（如 Illegal JSON）或誘發崩潰的測試，必須配置獨立的 **ROS Namespace**，避免毒性訊息污染全域 Topic 導致並行測試失效。

#### 2.8.2 [Python/rclpy] 執行緒穩定性與退出優化
*   **SIGKILL 預防 SOP**：
    *   **現象**：高負載或頻繁非同步任務之節點，在測試結束時常噴出 `SIGKILL` 報測。
    *   **誘因**：`finally` 區塊中的 `rclpy.shutdown()` 在 Python GIL 與 RMW 資源回收競爭下易發生死鎖。
    *   **優化**：建議優先移除類別內或 `main` 函式中的 `rclpy.shutdown()`，僅保留 `node.destroy_node()`。將資源回收交由 OS 緩衝處理，可顯著提升退出穩定性。
*   **測試實例資源隔離 (Resource Isolation per Suite) [Python 專屬]**：
    *   為避免異步任務重入 (Re-entrancy) 或 Context 污染導致的 `ValueError`，測試腳本應於每個 `setUp` 中建立專屬的 `SingleThreadedExecutor` 實例，並於 `tearDown` 中明確呼叫 `executor.remove_node()` 與 `node.destroy_node()`，嚴禁跨 Test Case 複用具備內部狀態的執行器。
*   **Context 健壯性**：測試腳本應統一使用 `if not rclpy.ok(): rclpy.init()`，確保在 Context 異常中斷後仍能正確重啟。

#### 2.8.3 [C++/rclcpp] 資源生命週期與並發指引
*   **RAII 優雅退出**：C++ 應維持 `rclcpp::shutdown()` 的標準呼交，並利用 RAII 機制（如 `shared_ptr`）確保節點銷毀時通訊資源能正確回收。
*   **白箱保護**：預期會導致崩潰的 Robust 測試，必須使用 GTest `ASSERT_DEATH` 語法進行保護，避免個別測項的 Segfault 導致整個組件測試套件中斷。

#### 2.8.4 全域通訊資料污染與上下文鍵值隔離規範 (Global Communication Resource & Context Isolation)
*   **現象與痛點**：GTest/Pytest 常在同一個進程 (Process) 或共用的 RMW 下循序/並行運行所有測試案例。在 ROS 2 中，若多個測試案例訂閱相同的全域話題（如 `/tf`、`/detections`、`/diagnostics` 或 `/joint_states`），後半段案例極易收到前半段案例遺留或遲到的歷史 DDS 訊息（Transient-local 或 Late-joining 污染），造成測試隨機失效 (Flaky Tests)。
*   **隔離指引**：強烈建議為每個獨立的 `TEST` 或 `TEST_F` 案例注入**獨一無二且不重疊的「上下文鍵值 (Unique Context Key)」**（例如：在影像 Header、TF Parent ID、或資料名稱中，使用 `homography_camera_frame`、`zero_intrinsics_camera_frame` 等特異性識別碼 `frame ID`）。
*   **Callback 防禦性過濾**：在訂閱者的 Callback 中，**必須嚴格預檢並過濾此 Context Key**，只對符合當前案例 ID 的消息進行數值斷言與狀態更新，徹底隔絕跨測項的 DDS 全域通訊資料污染。

### 2.9 Python 專屬測試與 Mock 規範 (Python-Specific Mocking Standards)
由於 Python (`rclpy`) 缺乏 C++ 的強型別與 `private` 存取限制，進行組件測試時極易發生過度 Mock 的問題，導致測試失去真實性。
1.  **嚴格限制 Mock 範圍 (Strict Mock Boundaries)**：
    *   **禁止**使用 `unittest.mock.patch` 覆蓋 `rclpy.node.Node` 的核心通訊機制（如 `create_publisher`, `create_subscription`, `publish` 等）。組件測試必須透過實際發送/接收 ROS 訊息來驗證 I/O 契約。
    *   **允許** Mock 的對象僅限於：無法在測試環境重現的 OS 系統呼叫（如 `os.system('nmcli...')`）、硬體驅動介面、或是延遲函數（如 `time.sleep` 以加速測試）。
2.  **非同步狀態更新的等待機制**：在 Python 黑箱測試中，發送訊息後，必須實作輪詢迴圈（Polling Loop）搭配超時機制（Timeout）來等待 `rclpy.spin_once` 處理 Callback，嚴禁使用無條件的固定延遲（如 `time.sleep(1)`）來等待狀態同步。


### 2.10 AI 協作手動退路機制 (AI Manual Fallback Strategy)
在 AI Agent 協助建立或修改測試檔與文件時，若因檔案過大或正則匹配限制導致 `replace` 等檔案修改工具頻繁失敗或超時：
*   AI Agent 必須具備 **「主動放棄工具操作」** 的意識。
*   AI 應直接將需要修改的精確內容（包含行號上下文與修改後字串）輸出在對話中，並請求人類開發者進行手動更新，嚴禁在沒有進展的情況下盲目重試消耗資源。

### 2.11 退出碼驗證規範
所有測試腳本末尾必須包含 `TestProcessOutput` 類別，使用 `launch_testing.asserts.assertExitCodes` 驗證受測節點的退出狀態。除非特殊診斷需求，原則上預期退出碼皆為 `[0]`。

### 2.12 Python 負向測試之完全隔離實作 (Isolated Crash Testing)
當測項目的是注入毒性資料並驗證「防護網」是否存在時（如 JSON 魯棒性測試），為避免受測節點死亡導致測試框架噴出混亂的連鎖錯誤，必須採用以下隔離機制：
*   **攻擊即撤 (Fire-and-Forget)**：發布毒性訊息後，僅進行極少次數的 `spin_once` 探測。不應使用長時 `while` 循環，以免與系統關閉機制競爭。
*   **異常捕捉保護**：在測試腳本的 `spin_once` 調用周圍，必須使用 `try-except` 區塊捕捉並忽略 `ExternalShutdownException`。
*   **獨立文件原則 (One Crash, One File)**：每個預期會導致崩潰的攻擊案例，必須獨立於一個測試檔案中，嚴禁與一般邏輯測項混用，以確保失敗日誌的精確性。

---

## 3. 文件生成標準作業程序 (Documentation SOP)

本節規範所有測試相關文件與產出物的標準存放結構，以確保一致性與可讀性。

### 3.0 標準測試目錄結構 (Standard Test Directory Structure)
所有測試相關的程式碼、文件與報告，皆必須存放於套件根目錄下的 `test/` 資料夾，並遵循以下結構：

```
test/
├── component/                      # 組件測試 (C++ GTest/Launch)
├── integration/                    # 整合測試 (Python Pytest)
├── unit/                           # 單元測試 (C++ GTest)
│
├── General_Testing_Rules.md        # 通用測試規範 (本文件)
├── Specific_Testing_Rules.md       # 特定專案測試規範
├── Test_Details.md                 # 詳細測試規格書
│
└── report/                         # 測試報告與產出物
    ├── Test_Report_Analysis.md     # 測試結果分析報告
    └── Test_Result/                # CI 執行後產生的原始數據
        ├── Coverage_Reports/       # 覆蓋率報告 (HTML/Summary)
        ├── Failed_Test_Logs/       # 失敗日誌 (stdout_stderr.log)
        ├── Test_Summary_Chart.png  # 測試結果圖表
        └── Test_Summary.png        # 測試結果摘要
```

### 3.1 測試產出物存放結構 (Artifacts Structure)
為確保後續自動化分析路徑一致，CI 產出之成果必須存放於 `test/report/Test_Result/`，並依循以下子目錄結構：
*   `/Failed_Test_Logs/`: 存放 `stdout_stderr.log` 等原始日誌（**人工分析之首要依據**）。
    *   **判定準則**：請注意，**若測試全數通過，此目錄下將不會產生日誌檔案**。在此情況下，應以根目錄下的總結圖表（如 `Test_Summary.png`）作為測試通過之判定基準。若存在失敗日誌，則必須深入分析以溯源錯誤。
*   `/Coverage_Reports/`: 存放 `Summary.md` 等覆蓋率分析檔案與 HTML。
*   `/`: 根目錄放置總結圖表 (如 `Test_Summary.png`)。
*   **關於 XML 原始數據**：JUnit XML (`.xml`) 檔案主要供 CI 系統（如 Azure DevOps）後端統計使用，不具備本地網頁渲染能力。**本規範不要求保留或人工分析此類檔案**，分析時應優先參考原始日誌。

### 3.2 測試規格書 (`Test_Details.md`)
本文件必須作為開發文件到測試碼的精確映射對照表

*   **檔案存放位置**：必須存放於測試根目錄 **`test/Test_Details.md`**，因其屬長期維護之規格文件。
*   **目錄索引 (TOC)**：文件開頭必須包含具備可點擊錨點連結的「目錄索引」，以利快速跳轉至 1.1.1.1 等細部測項。
*   **標題層級規範**：為防止渲染字體過小，**最高層級僅使用至 Level 3 (`###`)**。
*   **測試分層之彈性縮減規範 (Flexible Hierarchical Structuring)**：
    *   雖然規格書推薦採用標準四層編號（`## 1.` -> `### 1.x` -> `### 1.x.x` -> `### 1.x.x.x`），但必須保持高度寫法彈性，拒絕教條式套用。
    *   **扁平化準則**：若特定測試檔僅聚焦於測試「單一功能類別」或「小型運算單元」，**無需強行分拆至 4 層目錄**。可視情況將目錄扁平化為 2 層（如直接在 `### 1.x` 級別下展開）或 3 層，避免過度工程化（Over-engineering）導致維護成本高昂。
*   **測試與測項名稱之位置與格式聲明**：
    在每個具體測試子標題的下方必須配備專屬表格，欄位須包含：`測試動作 / 輸入資料`、`預期結果`、`驗證重點`，**嚴禁將多個測項整併至同一表格**。而在 I/O 驗證表格的上方，**必須顯式且完整地使用 Bullet Points** 指明該測項所對應的真實測試源碼檔與 GTest/Pytest 的 Case 名稱，格式必須完全對齊以下規範：
    *   `*   **測試檔名稱**：[測試檔案檔名，例如：test_apriltag_node_whitebox.cpp]`
    *   `*   **測項名稱**：[精確測試函數名稱，例如：AprilTagWhiteBoxCustomTest.ExplicitFrameOverride]`
*   **精密斷言與預期輸出細緻化 (Precise Assertions & Detailed Expectations)**：
    *   I/O 表格中的 **「預期結果」** 與 **「斷言 / 驗證重點」** 欄位**絕對禁止使用模糊空泛的描述**（如：「驗證正確」、「EXPECT_OK」、「程式無崩潰」）。
    *   **實質物理與數值指標化**：必須詳細寫出實質物理數值、精確型別、幾何約束、浮點數數學容差（如：平移 Z > 0m 且容差 $\pm 1e-4$、影像編碼必為 `bgr8` 且包含特定飽和像素、回傳值非空且長度大於 0 等），以此提供可直接轉譯為 C++ `EXPECT_GT`/`EXPECT_NEAR` 或 Python `assert` 的高精準度驗證基礎。
*   **架構輔助**：在大類別標題下必須提供 ASCII 繪製的測試架構圖。

### 3.3 測試分析報告 (`Test_Report_Analysis.md`)
本報告必須具備技術深度，而非僅是數據加總。報告中必須包含「測試結果與失敗測項分析」段落。

*   **檔案存放位置**：必須存放於報告目錄 **`test/report/Test_Report_Analysis.md`**。
*   **目錄索引 (TOC)**：文件開頭必須包含「目錄索引」，方便導覽至各項分析結果。
*   **生成時機 (Generation Timing)**：本文件屬「執行後產出」。在開發初期或 `Test_Result/` 目錄尚無資料時，**不應建立此文件**。
*   **資料來源連結**：開頭必須包含可點擊的相對路徑連結，指向 `Test_Result` 目錄中的 Log、Coverage Summary 與源碼。
*   **數據與測項統計標準**：
    *   **測項總數 (Total Cases)**：必須以 CI 系統（如 Azure DevOps）識別出的獨立測項函數（Test Case）數量為準，而非 CTest 的測試流程數。
    *   **預期跳過 (Expected Not Executed)**：凡是在 `CMakeLists.txt` 中因架構設計（如需交由 Launch 啟動）而標記為 `SKIP_TEST` 的項目，在報告中應歸類為「預期內的 Not Executed」，以此與 CI 圖表數據對齊，並需在報告中給予說明。
*   **源碼級根因分析**：針對失敗測項，**必須溯源至程式碼細節**，並給予開發建議。
*   **覆蓋率反證**：結合高覆蓋率與失敗測項進行論證。如果覆蓋率未達標，應說明原因（如：屬於次要模組、或僅為開發階段之 Checkpoint）。
