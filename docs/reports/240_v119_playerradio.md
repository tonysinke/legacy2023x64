# 240 · V119：`playerradio` 命令、allowlist 与 3-token 节流

- 日期：2026-12-16
- 关联：报告 239（V118）
- 状态：**`CCSPlayer::ClientCommand` 新增 `playerradio`；默认按 2023 allowlist 将 15 个 `Radio.*` 音效映射到文本，并按 `sv_radio_throttle_window` 提供每个玩家 3 个 token。**

## 依据与改动

- 2023 `sv_playerradio_use_allowlist`（默认 1）依赖 `playerradio` 客户端命令；2023 反编译中该命令：
  - allowlist 分支从一组 sound/text 对中查找参数；
  - allowlist 关闭且提供 3 个参数时走 raw `<sound> <text>`；
  - 每次成功发送前调用节流函数；反编译函数维护 3 个时间戳 token，窗口取 `sv_radio_throttle_window`（默认 10s）。
- `cs_player.cpp`：新增 `CCSPlayer::ConsumeRadioToken()`、15 对 2023 allowlist、`playerradio` 命令处理；
- `cs_player.h`：新增 `ConsumeRadioToken()` 与 `float m_flRadioTokenTimes[3]`，构造函数初始化为 -1。

补丁：`work\src_backfill\v119_v4_playerradio.patch`。

## 验证

- v143 server 构建 `MSBUILD_EXIT=0`；client 未改，保持 V118。
- 新 `server.dll`：13,197,824 字节，SHA-256
  `e2cc3fd606b5558c80d2e414ddd8909e52afa45a13fc52922779c991007644b0`。

## 边界

- 未做实际客户端 `playerradio` 调用或 3-token 超时行为的运行时验证；
- 未实现 2023 的 `playerchatwheel` 路径及其他 radio 节流细节。
