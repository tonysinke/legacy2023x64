# 174 · V59：V1 `CInventoryManager::Init` 的两个 2023 shared-object 类

- 日期：2026-12-16
- 关联：报告 95（V1 差异证据）
- 状态：**已补 `CEconAccountSeasonalOperationGS`、`CEconQuestProgress` 类定义/类型 ID/Proto 消息，并在 `CInventoryManager::Init` 注册；未做 GC/共享对象网络运行验证。**

## 一、2023 证据

- 2023 `server.dll` 的 `CInventoryManager::Init` 反编译（`decomp_candidates.txt:4185-4255`）在原有 3 个类后依次注册：
  - 类型 ID `0x29`（41）：`CEconAccountSeasonalOperationGS`
  - 类型 ID `0x2e`（46）：`CEconQuestProgress`
- 2023 RTTI/虚表确认：
  - 服务端存在 `CProtoBufSharedObject<CSOAccountSeasonalOperation, 41>`；
  - 服务端存在 `CProtoBufSharedObject<CSOQuestProgress, 46>`；
  - 客户端还存在 `CProtoBufSharedObject<CSOAccountSeasonalOperation, 40>`（本轮同时补了该类定义，但按服务端 `Init` 证据只注册 GS 版本）。
- `CSOQuestProgress` 在 2019 源码的 `cstrike15_gcmessages.proto` 中已存在，字段与 2023 一致（`questid=1` key_field、`points_remaining=2`、`bonus_points=3`）。
- `CSOAccountSeasonalOperation` 在 2019 源码中不存在。从 2023 `server.dll` 内嵌 FileDescriptorProto 提取并解码 `DescriptorProto` 得到 7 个字段：
  `season_value=1 (key_field)`、`tier_unlocked=2`、`premium_tiers=3`、`mission_id=4`、
  `missions_completed=5`、`redeemable_balance=6`、`season_pass_time=7`，均为 `optional uint32`。

## 二、改动

1. `cstrike15_gcmessages.proto`：新增 `message CSOAccountSeasonalOperation`（7 个字段，字段 1 标记 `key_field`）。
2. `econ_item_constants.h`：在 `EEconTypeID` 中补：
   - `k_EEconTypeAccountSeasonalOperation = 40`
   - `k_EEconTypeAccountSeasonalOperationGS = 41`
3. `econ_game_account_client.h`：新增 3 个 `CProtoBufSharedObject` 子类：
   - `CEconAccountSeasonalOperation`（type 40，暂未注册）
   - `CEconAccountSeasonalOperationGS`（type 41）
   - `CEconQuestProgress`（type 46，复用已有 `CSOQuestProgress`）
4. `econ_item_inventory.cpp` 的 `CInventoryManager::Init`：在原有 3 个注册之后新增：
   ```cpp
   REG_SHARED_OBJECT_SUBCLASS( CEconAccountSeasonalOperationGS );
   REG_SHARED_OBJECT_SUBCLASS( CEconQuestProgress );
   ```
5. 使用仓库自带 `devtools/bin/protoc.exe`（libprotoc 2.5.0）重新生成
   `game/server/generated_proto/cstrike15_gcmessages.pb.h/.cc` 与
   `game/client_panorama/generated_proto/cstrike15_gcmessages.pb.h/.cc`。

补丁：`work\src_backfill\v59_econ_shared_objects.patch`（proto + 枚举 + 类 + 注册；
生成的 `.pb.h/.cc` 未纳入该文本补丁，需要时按报告命令重新生成）。

## 三、构建与验证

- v143 server 构建：`MSBUILD_EXIT=0`，0 个 error；链接仅保留既有 `LNK4042`/`LNK4098` 警告。
- 新 `server.dll`：13,155,840 字节，SHA-256
  `831c7434dad89c42a126850aedd16964ad2dfd329c2234982585491facdd8e83`。
- 上一版 V58 `server.dll`（13,149,696 字节，SHA `4a5a322d...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV59EconSharedObjects_20261216`。
- V58 → V59 服务端二进制字符串计数：
  - `CEconAccountSeasonalOperationGS` 0→5
  - `CEconAccountSeasonalOperation` 0→5
  - `CEconQuestProgress` 0→5
  - `CSOAccountSeasonalOperation` 0→3
  - `CSOQuestProgress` 2→3
  - `BuildCacheSubscribed(CEconQuestProgress)` 0→1
  - `Create(CEconAccountSeasonalOperationGS)` 0→1
- 本地 `de_dust2` 40 秒：
  - 进程存活，模块列表加载 `d:\csgo_x64test_dsh\csgo\bin\x64\server.dll`；
  - `Host_NewGame` 2、`Engine Error` 0、`Unable to localize` 0、`PNG load error` 0；
  - `PrecacheScriptSound` 3、`Failed to load models` 2、`multiply defined` 1。

## 四、边界

- 未连接 GC/真实库存，未验证 `CEconAccountSeasonalOperationGS` / `CEconQuestProgress`
  的缓存订阅、创建、更新、序列化往返或客户端显示。
- 只注册了服务端 2023 `Init` 反编译中出现的 `GS` 与 `QuestProgress` 两个类；
  `CEconAccountSeasonalOperation`（type 40）只补了类定义，未注册（按服务端证据）。
- 由于 `CInventoryManager::Init` 在共享代码中，同一注册也会编入客户端；
  客户端源码已同步更新 proto 生成物，但本轮未重建/部署 client DLL。
- `CSOQuestProgress` 的消息字段未变；`CSOAccountSeasonalOperation` 的字段来自 2023
  server.dll 内嵌 descriptor，未验证是否与客户端 proto 描述符逐字节一致。
- 资源层、官方安装、VPK、`vmtcache.txt` 未改。目标仍保持 active。

## 五、产物

- `work\src_backfill\v59_econ_shared_objects.patch`
- `work\src_backfill\cstrike15_gcmessages.proto.origV59`
- `work\src_backfill\server_cstrike15_gcmessages.pb.h.origV59`、`...pb.cc.origV59`
- `work\src_backfill\client_cstrike15_gcmessages.pb.h.origV59`、`...pb.cc.origV59`
- `work\src_backfill\econ_item_constants.h.origV59`、`econ_game_account_client.h.origV59`、`econ_item_inventory.cpp.origV59`
- `work\x64test\v59_econ_shared_objects\server.dll`、`server_build.log`
- `work\x64test\v59_econ_shared_objects\client_console_v59_local_20261216.log`
- `work\x64test\v59_econ_shared_objects\v59_econ_shared_objects_evidence.txt`
- `scripts\make_v59_patch.py`
