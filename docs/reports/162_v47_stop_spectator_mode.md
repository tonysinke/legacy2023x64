# 162 · V47 候选：`CS_UM_StopSpectatorMode` 客户端 handler

- 日期：2026-12-15
- 关联：待办项“Investigate missing client handler for CS_UM_StopSpectatorMode (unknown usermessage 29)”
- 状态：**已在 `clientmode_csnormal` 注册并实现 `StopSpectatorMode` usermessage handler：收到消息时调用本地玩家的 `ResetObserverMode()`。**

## 一、候选与证据

- 当前 2019 源码的 `cstrike15_usermessages.proto` 已有：
  - `CS_UM_StopSpectatorMode` 枚举（generated enum 值 29）；
  - `message CCSUsrMsg_StopSpectatorMode { optional int32 dummy = 1; }`；
  - generated proto `.pb.cc/.pb.h` 中已有 `CCSUsrMsg_StopSpectatorMode`。
- 当前客户端 `clientmode_csnormal.cpp` 没有该消息的 `HOOK_MESSAGE`、binder 或 handler；
  因此收到 usermessage 29 时会出现 unknown usermessage 警告。
- 2023 `server.dll` 与 `client.dll` 均包含 `CS_UM_StopSpectatorMode` 字符串。
- 现有 `C_BasePlayer::ResetObserverMode()`（`shared/baseplayer_shared.cpp`）会：
  - 清空 `m_hObserverTarget`；
  - 将 `m_iObserverMode` 设为 `OBS_MODE_NONE`；
  - 客户端侧调用 `UpdateVisibility()`。

## 二、改动

### 1. `clientmode_csnormal.cpp`

- 声明 `__MsgFunc_StopSpectatorMode`；
- `HOOK_MESSAGE( StopSpectatorMode )` 注册；
- 实现：

```cpp
bool __MsgFunc_StopSpectatorMode( const CCSUsrMsg_StopSpectatorMode &msg )
{
    C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
    if ( pLocalPlayer )
    {
        pLocalPlayer->ResetObserverMode();
    }

    return true;
}
```

### 2. `clientmode_csnormal.h`

新增 `CUserMessageBinder m_UMCMsgStopSpectatorMode;`。

补丁：
- `work\src_backfill\v47_stop_spectator_mode_clientmode_csnormal_cpp.patch`
- `work\src_backfill\v47_stop_spectator_mode_clientmode_csnormal_h.patch`
- 合并补丁：`work\src_backfill\v47_stop_spectator_mode_clientmode_csnormal.patch`

## 三、构建与验证

- v143 `client_panorama` 构建成功：`CLIENT_EXIT=0`，0 个 error；
  `clientmode_csnormal.cpp` 重编。
- 新 `client_panorama.dll`：24,843,776 字节，SHA-256
  `143bc9c81b63500846bd3e14fe3fe08dd8618fb1528df4c80a319afa330e7f84`。
- 上一版 `client_panorama.dll`（`80d3a187...`，24,842,752 字节）已备份为
  `csgo\bin\x64\client_panorama.dll.bak_preV47StopSpectatorMode_20261215`。
- 服务端 `server.dll` 保持 V45 的 `cb4d7684...`。
- 本地 `de_dust2` 运行 40 秒存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；
  `unknown usermessage` 计数 0；白名单警告保持 13 条 / 13 唯一。

## 四、边界

- 当前 2019 server 源码中未发现发送 `CS_UM_StopSpectatorMode` 的位置，因此本地普通
  `de_dust2` 冒烟无法触发该消息；未做“收到消息 29”的实际运行验证。
- 未反编译 2023 客户端 handler；`ResetObserverMode()` 行为依据消息名与本地现有 API 推断。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v47_stop_spectator_mode_clientmode_csnormal_cpp.patch`
- `work\src_backfill\v47_stop_spectator_mode_clientmode_csnormal_h.patch`
- `work\src_backfill\v47_stop_spectator_mode_clientmode_csnormal.patch`
- `work\src_backfill\clientmode_csnormal.cpp.origV47`
- `work\src_backfill\clientmode_csnormal.h.origV47`
- `work\x64test\v47_stop_spectator_mode\client_panorama.dll`、`client_build.log`
- `work\x64test\v47_stop_spectator_mode\client_console_v47_local_20261215.log`
- `work\x64test\v47_stop_spectator_mode\v47_stop_spectator_mode_evidence.txt`
