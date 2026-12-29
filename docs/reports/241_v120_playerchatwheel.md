# 241 · V120：`playerchatwheel` 命令

- 日期：2026-12-16
- 关联：报告 240（V119）
- 状态：**`CCSPlayer::ClientCommand` 新增 `playerchatwheel`；校验 `CW.` 前缀、消耗 radio token 后调用 `Radio(sound,text,true)`。**

## 依据与改动

- 2023 反编译的 `ClientCommand` 路径存在 `playerchatwheel`：
  - 需要 2 个参数，错误文本为 `Need two arguments to playerchatwheel`；
  - 音效名长度至少 4 且必须以 `CW.` 开头，否则 `Chatwheel sounds begin with CW.`；
  - 通过 radio token 节流后发送 radio 音效。
- `cs_player.cpp` 在 `playerradio` 命令后追加对应分支，复用 `ConsumeRadioToken()` 与 `Radio()`。

补丁：`work\src_backfill\v120_v4_playerchatwheel.patch`。

## 验证

- v143 server 构建 `MSBUILD_EXIT=0`；client 未改，保持 V118。
- 新 `server.dll`：13,197,824 字节，SHA-256
  `b83c94e22bdbdad7020abe78d89e853a33a969d30898b9a4e4db88cc270b6138`。

## 边界

- 未做 `playerchatwheel` 的客户端/引擎调用验证；
- `Radio()` 的自动触发标志采用 `true`，与 2023 调用的最后一个布尔参数语义未完全确认。
