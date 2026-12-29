# 150 · V35 候选：`mp_guardian_force_collect_hostages_timeout` 强制收人质超时

- 日期：2026-12-15
- 关联：报告 141（缺失 cvar 清单）
- 状态：**已添加 `mp_guardian_force_collect_hostages_timeout`，并在 `CCSPlayer::CoopUpdateChecks`/`CCSBot::CoopUpdateChecks` 的强制收人质判断中替换硬编码 50 秒。**

## 一、候选与证据

- 2023 初始化数据：
  - 默认值 `"50"`；
  - flags `0x80004` = `FCVAR_GAMEDLL | FCVAR_RELEASE`；
  - 帮助文本 `"Force bots to collect hostages after this amount of time if no enemy has been seen."`。
- 2023 函数 `CCSBot::CoopUpdateChecks`（`0x104f8330`）逻辑：
  - 读取该 cvar（`GetInt`）；
  - 若要判定“强制收人质”的时间已到，则使用该 cvar 而非硬编码 50；
  - 其余条件与当前相同：Guardian、存活、非冻结/热身/回合结束、未见敌人超过 20 秒、 hostage rescue map、任务不是 `COLLECT_HOSTAGES`。
- 当前 2019 源码 `cs_bot_update.cpp` 中为硬编码：
  `(gpGlobals->curtime - flStart) > 50`。

## 二、改动

修改 `server\cstrike15\bot\cs_bot_update.cpp`：

```cpp
ConVar mp_guardian_force_collect_hostages_timeout(
    "mp_guardian_force_collect_hostages_timeout",
    "50",
    FCVAR_GAMEDLL | FCVAR_RELEASE,
    "Force bots to collect hostages after this amount of time if no enemy has been seen." );

// CCSBot::CoopUpdateChecks:
if ( CSGameRules()->IsHostageRescueMap()
     && (gpGlobals->curtime - flStart) > mp_guardian_force_collect_hostages_timeout.GetInt()
     && GetTask() != CCSBot::COLLECT_HOSTAGES )
```

默认值 50 保持原行为。

补丁：`work\src_backfill\v35_guardian_hostage_timeout.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；`cs_bot_update.cpp` 重编
  （仅有 C4819 文件编码警告）。
- 新 `server.dll`：13,134,336 字节，SHA-256
  `98e936c8b0c1705c4c169771999ae2f04edc9c5d5e1452e4216c33d142a7d4b9`。
- 上一版 `server.dll`（`62db43cd...`，13,133,824 字节）已备份为
  `csgo\bin\x64\server.dll.bak_preV35GuardianHostage_20261215`。
- DLL 字符串计数：
  - `mp_guardian_force_collect_hostages_timeout` 旧=0 → 新=1；
  - 帮助文本旧=0 → 新=1。
- 白名单缺失 cvar 警告：51 条 / 49 个唯一 → **49 条 / 48 个唯一**
  （该 cvar 在白名单中出现两次，因此警告总数减少 2、唯一数减少 1）。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3；无 csgo 崩溃事件。

## 四、边界

- 未在 Guardian/ hostage rescue 对局中实际触发“50 秒后强制收人质”并对照自定义超时；
  默认值 50 保持原行为。
- 其它 Guardian cvar（`sv_guardian_extra_equipment_ct/t`、
  `sv_guardian_refresh_ammo_for_items_on_waves`、`sv_guardian_reset_c4_every_wave`）
  未实现。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。
- 目标“23版x64源码层补齐”仍未完成，保持 active。

## 五、产物

- `work\src_backfill\v35_guardian_hostage_timeout.patch`
- `work\src_backfill\cs_bot_update.cpp.origV35`
- `work\x64test\v35_guardian_hostage\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v35_guardian_hostage\client_console_v35_local_20261215.log`
- `work\x64test\v35_guardian_hostage\v35_guardian_hostage_evidence.txt`
