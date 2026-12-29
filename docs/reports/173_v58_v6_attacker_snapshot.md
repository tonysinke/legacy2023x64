# 173 · V58：V6 `CTakeDamageInfo` attacker 快照与 `CreateWeaponKillGameEvent` 回退

- 日期：2026-12-16
- 关联：报告 99/100（V6 `stomp_damage` 与遗留数值 attacker 回退）
- 状态：**已补 2023 `CTakeDamageInfo` 的 attacker 快照字段（服务端生产）与 `CreateWeaponKillGameEvent` 的延迟击杀 event attacker 回退；未做击杀时 attacker 已断线的运行时验证。**

## 一、2023 证据

- `CreateWeaponKillGameEvent`（2023 VA `0x10412a90`，反编译 `diff_round2_decomp.txt:445-448`）在取得
  `pScorer` 后新增：
  - `pScorer == NULL && pKiller == NULL`；
  - `CTakeDamageInfo` 的 `+0x60` 字节为 0（有效快照）；
  - `+0x68` 字节非 0（快照实体在受伤时存活）；
  - 成立时用 `+0x7c` 的用户 ID 作为 `event->attacker`。
- `CTakeDamageInfo` 2023 构造代码（`FUN_103a20a0` / `FUN_103a1fb0` / `FUN_103a2e90`）确认：
  - `+0x60` 是快照有效性标记（无 attacker 时默认为 1）；
  - `+0x64` 缓存 attacker 句柄；
  - `+0x68` 来自实体的存活判定；
  - `+0x6c` 为实体索引、`+0x78` 为队伍、`+0x7c` 为用户 ID；
  - 快照在 `Init` 阶段产生，`+0x7c` 来自玩家 edict 的 user ID。
- 2019 源码 `CTakeDamageInfo::Init` 只有 `m_hAttacker = pAttacker ? pAttacker : pInflictor`，没有用户 ID 快照；因此需要在伤害产生时捕获，而不能等到击杀事件时再查实体。

## 二、改动

1. `takedamageinfo.h`：
   - 新增服务端快照字段：`m_bAttackerSnapshotValid`、`m_bAttackerAlive`、`m_iAttackerEntIndex`、`m_iAttackerTeamNumber`、`m_iAttackerUserID`；
   - 新增只读 getter：`HasCachedAttackerUserID()`、`GetCachedAttackerUserID()`。
2. `takedamageinfo.cpp` 的 `CTakeDamageInfo::Init`：
   - 先清空快照；
   - `GAME_DLL` 下从 `pAttacker`（为空时回退到 `pInflictor`，与 2019 `m_hAttacker` 的语义一致）记录实体索引、队伍、存活状态；
   - 实体存活且可转为 `CCSPlayer` 时缓存 `GetUserID()`。
3. `cs_gamerules.cpp` 的 `CreateWeaponKillGameEvent`：
   - 在 `GetDeathScorer` 后，当 `pScorer == NULL && pKiller == NULL` 且快照有效/存活/用户 ID 非 0 时，使用缓存用户 ID 初始化 `killer_ID`。

补丁：`work\src_backfill\v58_attacker_snapshot.patch`。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；共享头改动导致 `takedamageinfo.cpp`、`cs_gamerules.cpp`
  以及其它引用 `CTakeDamageInfo` 的已跟踪源文件重编；链接仅保留既有 `LNK4042`/`LNK4098` 警告。
- 新 `server.dll`：13,149,696 字节，SHA-256
  `4a5a322dc90c3271d98efc0ecf7fd6da8e6e453d51dfeca582d87ab94c865b2b`。
- 上一版 V57 `server.dll`（13,148,672 字节，SHA `d76bde4b...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV58AttackerSnapshot_20261216`。
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1，与上一版一致。
- 本轮无新增字符串字面量，因此未用字符串计数作为验证；验证依据为 2023 偏移/构造器反编译、源码构建与启动冒烟。

## 四、边界

- 2019 `CTakeDamageInfo` 的 public API 仍保持“构造函数/Set 接收实体指针”；
  未改成 2023 构造器直接接收 32 字节 attacker 快照对象的调用方式，只补了
  `CreateWeaponKillGameEvent` 需要的快照语义与回退。
- 只覆盖 `pScorer == NULL && pKiller == NULL` 时的 user ID 回退；未验证 `pKiller` 已被回收、
  `pInflictor` 仍存在等组合，也未在真实断线/移除 attacker 的击杀中验证。
- 2023 快照的 `+0x74`（时间字段）和 `+0x69`（实体身份标记）未逐项还原；其它 2023 消费者若依赖这些字段，
  仍需后续对齐。
- 仅重建/部署了 server；共享头也影响 client 编译，但 client 未在本次重建。
- 资源层、官方安装、VPK、`vmtcache.txt` 未改。目标仍保持 active。

## 五、产物

- `work\src_backfill\v58_attacker_snapshot.patch`
- `work\src_backfill\takedamageinfo.h.origV58`、`takedamageinfo.cpp.origV58`、`cs_gamerules.cpp.origV58`
- `work\x64test\v58_attacker_snapshot\server.dll`、`server_build.log`
- `work\x64test\v58_attacker_snapshot\client_console_v58_local_20261216.log`
- `work\x64test\v58_attacker_snapshot\v58_attacker_snapshot_evidence.txt`
- `scripts\make_v58_patch.py`
