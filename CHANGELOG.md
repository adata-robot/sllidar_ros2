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
