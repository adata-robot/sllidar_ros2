## v1.1.0 — 2026-11-13

| | |
|---|---|
| Upstream project | [Slamtec/sllidar_ros2](https://github.com/Slamtec/sllidar_ros2) |
| Upstream release | 1.0.1 |
| Last upstream commit | `3430009` (2024-06-17) |

| Package | Version | Origin |
|---|---|---|
| `sllidar_ros2` | 1.1.0 | upstream 1.0.1 |

| Parameter | Values | Default | Runtime |
|---|---|---|---|
| `scan_stamp` | `mid`, `start` | `mid` | settable |

Stamp each scan at the mean measurement time of its published rays.
`sllidar_node_filter` used to stamp a scan when it started waiting for the
revolution, about 50 ms before the rays were measured on average. AMCL looks
up odom at that stamp, so while the robot turns it fits the scan with a stale
heading and keeps a yaw error of about 0.8 × ω × 50 ms after it stops
(2.3° at 1 rad/s).

- The new parameter `scan_stamp` picks the stamp. `mid` (default) takes the
  revolution start reported by the SDK plus the mean angle fraction of the
  kept rays; `start` restores the old stamp. Both can be set at runtime.
- Real robot (2026-10-30), runtime A/B between `start` and `mid`: the heading
  bias after in-place turns dropped by 0.4°, 0.9°, 1.0° and 2.7° at 0.3 to
  1.0 rad/s (predicted from the 50 ms offset: 0.6°, 1.0°, 1.7° and 2.1°).
- Only `sllidar_node_filter` changes; the upstream `sllidar_node` is untouched.

The interface is extended, not changed: topics, frames and the existing
parameters stay the same, and a launch file that does not set `scan_stamp`
keeps working. It does get the new `mid` stamp; set `scan_stamp` to `start`
for the old behavior. `package.xml` moves to `1.1.0`.

每筆 scan 的時間戳改成它發布出去的雷射點的平均量測時間。`sllidar_node_filter`
原本在開始等這一圈資料時就打時間戳，平均比雷射點實際量到的時間早約 50 ms。
AMCL 用這個時間戳去查 odom，所以車子旋轉時會拿舊的朝向去對 scan，停下後留下約
0.8 × ω × 50 ms 的角度誤差（1 rad/s 時 2.3°）。

- 新參數 `scan_stamp` 決定時間戳。`mid`（預設）用 SDK 回報的這一圈開始時間，
  加上保留下來的雷射點平均角度比例；`start` 是原本的時間戳。兩者都可以在執行中切換。
- 實車（2026-10-30）在執行中 A/B 切換 `start` 與 `mid`：原地旋轉後的朝向偏差在
  0.3 到 1.0 rad/s 分別少了 0.4°、0.9°、1.0°、2.7°（由 50 ms 偏移預估為 0.6°、1.0°、
  1.7°、2.1°）。
- 只改了 `sllidar_node_filter`，上游的 `sllidar_node` 沒動。

介面是擴充、不是修改：topic、frame 與原有參數都不變，沒有設定 `scan_stamp` 的
launch 檔照樣能用，但會改用新的 `mid` 時間戳；要原本的行為就把 `scan_stamp` 設成
`start`。`package.xml` 改為 `1.1.0`。

## v1.0.0 — 2026-10-06

| | |
|---|---|
| Upstream project | [Slamtec/sllidar_ros2](https://github.com/Slamtec/sllidar_ros2) |
| Upstream release | 1.0.1 |
| Last upstream commit | `3430009` (2024-06-17) |

| Package | Version | Origin |
|---|---|---|
| `sllidar_ros2` | 1.0.0 | upstream 1.0.1 |

This repository is a fork of the open-source project
[Slamtec/sllidar_ros2](https://github.com/Slamtec/sllidar_ros2), and carries
its full upstream history. The fork diverges after upstream release **1.0.1**;
the last commit taken from upstream is `3430009` (2024-06-17), which sets the
lidar's minimum range to 5 cm.

This is the first tag cut on this repository, and the start of our own version
line. Our version numbers are **not comparable** with upstream's — `v1.0.0`
here is *newer* than upstream `1.0.1`, not older.

Our changes on top of upstream:

- Add `src/sllidar_node_filter.cpp`, a filtering variant of the driver node
  that drops the returns the AMR must not treat as obstacles.
- Add `launch/amr_lidar.launch.py`, the AMR's own bring-up for the lidars, and
  `launch/filter_sllidar_s2e.launch.py` for the filtered S2E node.
- Add `config/example_two_lidar.yaml` for the dual-lidar setup, and retune it.
- Move the config path under `service/config`.
- Add `adata_modify_how_to_use.md` describing the changes above.
- Move the workspace path from `ros2_amr50` to `ros2_amr`.
- Reset `package.xml` from `1.0.1` to `1.0.0`.

Notes:

- There is no upstream `CHANGELOG.rst` in this package; upstream never shipped
  one. Our tags are recorded only in this file.
- The package version goes **downwards** (1.0.1 → 1.0.0). If this package is
  ever deployed as a `.deb` via bloom/apt, an already-installed 1.0.1 will not
  be upgraded to 1.0.0 automatically — purge first, or use
  `--allow-downgrades`. Building from source is unaffected.

本 repo fork 自開源專案
[Slamtec/sllidar_ros2](https://github.com/Slamtec/sllidar_ros2)，並保留完整的
上游歷史。分岔點在上游版本 **1.0.1** 之後，最後一筆取自上游的 commit 是
`3430009`（2024-06-17），內容是把光達的最小量測距離設為 5 公分。

這是本 repo 第一次打 tag，也是我們自有版本線的起點。我們的版號與上游的版號
**不可互相比較** — 這裡的 `v1.0.0` 比上游 `1.0.1` **新**，不是舊。

我們在上游之上的修改：

- 新增 `src/sllidar_node_filter.cpp`，驅動節點的過濾版本，濾掉 AMR 不應視為
  障礙物的回波。
- 新增 `launch/amr_lidar.launch.py`（AMR 自己的光達啟動檔）與
  `launch/filter_sllidar_s2e.launch.py`（過濾版 S2E 節點）。
- 新增雙光達設定 `config/example_two_lidar.yaml`，並重新調校。
- 將 config 路徑移到 `service/config` 之下。
- 新增 `adata_modify_how_to_use.md`，說明上述修改。
- 工作區路徑由 `ros2_amr50` 改為 `ros2_amr`。
- `package.xml` 由 `1.0.1` 重設為 `1.0.0`。

注意事項：

- 本套件沒有上游的 `CHANGELOG.rst`，上游從未提供。我們自己的 tag 只記在本檔案。
- 套件版號是**往下走**的（1.0.1 → 1.0.0）。若日後透過 bloom/apt 以 `.deb` 佈署，
  已安裝 1.0.1 的機器不會自動升級到 1.0.0 — 需先移除，或使用
  `--allow-downgrades`。從原始碼編譯不受影響。
