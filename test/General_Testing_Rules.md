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
*   **禁止行為**：嚴禁自行想像或假設開發文件中未定義的邏輯。測試程式碼應被視為開發文件規格的具體實踐。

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

---

## 2. 測試架構與實作規範 (Architecture & Implementation)

### 2.1 測試分類準則
*   **單元測試 (`test/unit/`)**：針對底層類別、演算法進行純 C++ 驗證。**嚴禁啟動 ROS 2 節點**。
*   **組件測試 (`test/component/`)**：針對單一 Node 的行為驗證。根據複雜度與測試深度需求，分為「黑箱行程」與「白箱類別」兩種實作型態，詳見 2.1.2 節。
*   **整合測試 (`test/integration/`)**：針對多節點交互、Timer 頻率、非同步狀態保持進行驗證。使用 `pytest`。

#### 2.1.2 組件測試型態選型 (Component Testing Methodology Selection)
應根據被測節點的特性與測試目標，選擇合適的實作框架：

1.  **黑箱行程測試 (Black-Box Process Testing)**：
    *   **實作方式**：使用 `launch_testing` 在獨立 OS 行程中拉起 Node。測試程式透過標準 Topic/Service 介面與其通訊。
    *   **適用對象**：協議轉換器、邊際閘道器、涉及大量外部資料解析 (JSON/XML) 或具有高崩潰風險之節點。
    *   **優點**：完美的崩潰隔離（One Crash, One File），測試環境最貼近真實部署狀況。
    *   **缺點**：無法存取內部私有變數，依賴非同步通訊導致執行效率相對較慢。

2.  **白箱類別測試 (White-Box Class Testing)**：
    *   **實作方式**：被測 Node 活在 GTest 主行程中（透過 Library 連結）。測試程式直接繼承該節點類別並使用 Wrapper/Friend 方式暴露內部成員。
    *   **適用對象**：導航路徑規劃、複雜決策邏輯、具備大量內部狀態且外部 Topic 輸出較少的核心邏輯節點。
    *   **優點**：執行極快，可精確驗證內部狀態機變數，無需 Launch 檔。
    *   **缺點**：發生 Segmentation Fault 會導致整個測試程式異常中斷。
    *   **強制要求**：若預期某段邏輯會導致崩潰（如魯棒性測試），**必須**使用 GTest 的 `ASSERT_DEATH` 語法進行隔離保護。

### 2.2 程式碼品質與最低門檻 (Quality Gate)
*   **行覆蓋率 (Line Coverage)**：針對專案核心邏輯檔案，其行覆蓋率原則上不得低於 **90%**（Primary Target 適用）。
*   **分支覆蓋率 (Branch Coverage)**：雖然不強制要求達到 90%，但所有的測試分析報告**必須揭露**分支覆蓋率數據。特別是針對硬體通訊之 `if/else` 攔截路徑，分支覆蓋率應作為 Code Review 時判斷防禦邏輯完整性的重要參考指標。
*   **註解強制性**：禁止刪除現有註解。新編寫的測試必須加上明確註解，說明測試意圖、邊界考量與測試原因。
*   **斷言訊息**：所有的 `ASSERT_*` 或 `EXPECT_*` 之後，**必須添加完整的英文錯誤訊息字串**（如 `<< "Error: IP address mismatch for interface lo"`）。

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

### 2.6 測試檔案隔離與命名規範 (File Isolation & Naming)
為了確保測試的獨立性並防止崩潰連鎖反應，必須遵守以下檔案切分原則：

1.  **邏輯與魯棒性分離 (Logic vs. Robustness)**：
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
*   **四層編號結構**：必須依賴數字前綴實作層級：
    *   `## 1. 測試類別`
    *   `### 1.x 測試檔名稱`
    *   `### 1.x.x 功能群組`
    *   `### 1.x.x.x 獨立測項名稱`
*   **獨立 I/O 表格**：**嚴禁將多個測項整併至同一表格**。每個 `### 1.x.x.x` 下方必須配備專屬表格，欄位須包含：`測試動作 / 輸入資料`、`預期結果`、`驗證重點`。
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