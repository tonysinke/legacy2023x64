# 114 · 视频 EOF 后重播与 Panorama Seek/PlayPause 修复

- 日期：2026-12-15
- 关联：`PROGRESS.md` 遗留项“非循环 WebM 播完后直接 Play 无法从头播放/Panorama 视频控件后退 15 秒仍需修正”；报告 96（video.dll FFmpeg 实现）、报告 113（音频回环）
- 状态：**根因已修复并重建部署：`video.dll` 在非循环视频 EOF 后调用 `Play()` 会从头重播；Panorama 的 `Seek` 钳制错误（MAX→MIN）和 `TogglePlayPause` 在 Stop 状态不调用 `Play()` 已修正。旧/新 `video.dll` 原生 `IVideoPlayer` 对照测试中，旧版退出码 2、新版退出码 0；主菜单与 `de_dust2` 冒烟通过。UI 键鼠交互的“后退 15 秒”/播放按钮仍需实机确认。**

## 一、源码修复

1. `tools\video_player\video_player.cpp`（`CVideoPlayer::Play`，第 137 行起）
   - EOF 后 `m_bEOF=true`、状态为 Stop、`m_flPausedAtSec=Duration`。原 `Play()` 直接进入 Play 状态，下一次 `RunFrame` 立即再次触发 End。
   - 修复：`Play()` 检测到 `m_bEOF` 时先调用 `SeekInternal(0.0)`（清 EOF、flush 解码器、时间归零），再进入 Play。
2. `src\panorama\controls\movieplayer.cpp`
   - `CMoviePlayer::Seek`（第 1049 行）：`unOffset = MAX(unOffset, duration)` 会把任何 Seek 推到片尾，导致“后退 15 秒”失效；改为 `MIN(unOffset, duration)`。
   - `CMoviePlayer::TogglePlayPause`（第 1073 行）：仅当状态为 Pause 或速度≠1 才 `Play()`，Stop 状态无动作。改为：正在播放且速度为 1 时 `Pause()`，否则 `Play()`。

## 二、构建产物

| 产物 | 大小 | SHA-256 | 说明 |
|---|---:|---|---|
| `video.dll` | 113,152 | `90bcec0093a4dae84f476710506b8b885376bf2b24e252db241894845cf6fe02` | VS2022 cl x64 + FFmpeg 8.1；含 EOF 重播修复 |
| `client_panorama.dll` | 24,840,192 | `28ff4a0a13a31036b9023e55d4beb616e8394cbe11787b944b8f294d4d3a1e84` | v143；含 Seek MAX→MIN 与 Toggle Stop→Play |
| `panoramauiclient.dll` | 1,971,712 | `f0661545cba14b84b95d5251cb5b0bf53f86a9eb1c829799dbf2871977027309` | v143；同上 |
| `panorama_client.lib` | 82,403,876 | `361ffabdc0201c9980f5bf965f823d43e8a7a8b2c53327354e7566718d0c62f0` | 静态库；`movieplayer.cpp` 已重新编译 |

- 构建日志确认 `controls/movieplayer.cpp` 重编且两个 DLL 重新链接；`panorama.dll` 不含 `CMoviePlayer`，未重建。
- 测试运行旧文件已备份：
  - `video.dll.bak_preVideoReplaySeekFix_20261215`（`714693da...`）
  - `panoramauiclient.dll.bak_preVideoReplaySeekFix_20261215`（`8bcf184a...`）
  - `client_panorama.dll.bak_preVideoReplaySeekFix_20261215`（`e26fa692...`）

## 三、验证

### 3.1 原生 `IVideoPlayer` EOF 重播对照

- 测试程序：`video_player_replay_test.exe`，通过 `LoadLibrary/GetProcAddress` 调用真实 `CreateVideoPlayer`/`Play`/`VideoPlaybackRunFrame`/`GetPlaybackState`/`GetCurrentPlaybackTime`。
- 视频：官方 `bonus.webm`（3,737ms，112 帧），非循环。
- **修复前**（`video.dll.prefix`，SHA `714693da...`）：
  - 首次播放到 End：112 帧，`current_ms=3737`；
  - EOF 后第二次 `Play()`：`start_ms=3737`，后续 0 个新帧，立即再次 End；`TEST_EXIT=2`。
- **修复后**（`video.dll.postfix`，SHA `90bcec00...`）：
  - 第二次 `Play()`：`start_ms=0`，250ms 内新解码 8 帧，随后完整播放到下一次 End，总计 112 帧；`TEST_EXIT=0`。
- 部署到测试运行后的 `bin\x64\video.dll` 重跑同一测试仍为 `TEST_EXIT=0`。

### 3.2 游戏冒烟

- 主菜单 30s：进程存活；模块列表含新 `video.dll`、`panoramauiclient.dll`、`client_panorama.dll`；日志 12,030 字节/159 行，`Engine Error` 0、音效/语音错误 0、`Unable to localize` 14、phonon 1。
- `de_dust2` 40s：进程存活；模块列表含上述新模块与 `server.dll`；日志 42,412 字节/794 行，`Host_NewGame` 2、`de_dust2` 8、`Engine Error` 0、音效/语音错误 0、`Unable to localize` 36、phonon 1。
- 冒烟后无残留 `csgo_win64`/`srcds_x64` 进程。

## 四、边界

- UI 键鼠交互未执行（项目规则禁用 computer-use）：Panorama 视频控件的“后退 15 秒”按钮、Stop→Play 点击路径只完成了代码修复、编译与游戏加载级冒烟；需在允许交互的实机测试中确认。
- 源码树 `PROGRESS.md` 中这两条视频遗留项在交互确认前未删除。
- 其余遗留：连续换图命令过多断线、换图后退出异常、Retakes/新盾服务端玩法、DeepStats、VPhysics-Jolt、VPK v1 偏移、真实 NVAPI、真实 x64 Steam Audio/phonon、本地化/材质警告、V1/V2/V4/V5、V6 数值回退、V7/V8/V10 回填仍待处理。
- 目标“23版x64全面补齐”尚未达到，保持 active。

## 五、产物

- `work\x64test\videoplayertest\video_player_replay_test.cpp`、`video_player_replay_test.exe`
- `work\x64test\videoplayertest\video_player_replay_test_prefix.log`、`video_player_replay_test_postfix.log`、`video_player_replay_test_deployed.log`
- `work\x64test\videoplayertest\video.dll.prefix`、`video.dll.postfix`
- `work\x64test\videoplayertest\video.dll`、`client_panorama.dll`、`panoramauiclient.dll`
- `work\x64test\videoplayertest\build2_*.log`、`video_build.log`
- `work\x64test\videoplayertest\console_mainmenu_after_videofix_20261215.log`、`console_dedust2_after_videofix_20261215.log`
- `work\x64test\videoplayertest\round22_video_fix_summary.txt`、`videoplayertest_evidence.csv`
