# 152 · V37 候选：`mp_dronegun_stop` 停止 Dronegun AI

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已添加 `mp_dronegun_stop`，并在 `CDronegun::ServerThink` 的目标搜索前按该 cvar 早退。**

## 一、候选与证据

- 2023 初始化数据：
  - 默认值 `"0"`；
  - flags `0x82000` = `FCVAR_REPLICATED | FCVAR_RELEASE`；
  - 帮助文本 `"if non-zero, stops AI on all droneguns."`。
- 2023 `CDronegun::ServerThink`（`0x1057cb40`）在目标搜索/攻击 AI 段之前读取该 cvar
  （`GetInt`）：
  - 非零 → 跳过 AI 实体搜索块；
  - 其前面仍执行 `VarInit`、下一次 think 调度、区域伤害/`IsDisoriented` 等前置逻辑。
- 当前 `dronegun.cpp` 的 `CDronegun::ServerThink` 没有该 cvar 检查，在
  `IsDisoriented()` 之后直接进入 `dev_dronegun_range` 实体搜索。

## 二、改动

修改 `shared\cstrike15\dronegun.cpp`：

```cpp
ConVar mp_dronegun_stop(
    "mp_dronegun_stop",
    "0",
    FCVAR_REPLICATED | FCVAR_RELEASE,
    "if non-zero, stops AI on all droneguns." );

// CDronegun::ServerThink, after the IsDisoriented() block:
if ( mp_dronegun_stop.GetBool() )
{
    return;
}
```

`SetNextThink` 已在函数前面设置，因此返回后仍保持 0.1 秒 think 周期，只是停止 AI 目标搜索。
默认值 0 保持原行为。

补丁：`work\src_backfill\v37_dronegun_stop.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`dronegun.cpp` 重编。
- 新 `server.dll`：13,134,336 字节，SHA-256
  `dbe3fd909df25662ad67c7b7ccef93c51b5b3372d403f60147a9f6cd65eb107f`。
- 上一版 `server.dll`（`5be30f05...`，13,134,336 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV37DronegunStop_20261215`。
- DLL 字符串计数：
  - `mp_dronegun_stop` 旧=0 → 新=1；
  - 帮助文本旧=0 → 新=1。
- 白名单缺失 cvar 警告：48 条 / 47 个唯一 → **47 条 / 46 个唯一**。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 未在 Danger Zone/Dronegun 对局中把 cvar 设为非零验证 AI 是否完全停止；默认值 0
  保持原行为。
- 2023 的 AI 段与当前代码可能存在其它差异；本轮只回填该 cvar 的门控位置。
- 其它缺失 cvar（`sv_guardian_reset_c4_every_wave`、技术暂停 cvars、Retake 等）
  未实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v37_dronegun_stop.patch`
- `work\src_backfill\dronegun.cpp.origV37`
- `work\x64test\v37_dronegun_stop\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v37_dronegun_stop\client_console_v37_local_20261215.log`
- `work\x64test\v37_dronegun_stop\v37_dronegun_stop_evidence.txt`
