# 134 · V14–V18 候选：5 个 `Precache` 补 `burning_character` 粒子预缓存

- 日期：2026-12-15
- 关联：报告 99（候选质量审计）、报告 132/133（V11+ 候选重基线）
- 状态：**已确认并回填 5 个类/函数中的 `PrecacheParticleSystem("burning_character")`。**

## 一、候选与反编译证据

5 个候选的 2023 函数均直接调用同一条粒子预缓存，而不是脚本音效：

```cpp
PrecacheParticleSystem( "burning_character" );
```

对应反编译中的调用形式为
`(**(code **)(*DAT_10ba252c + 0x20))(1,"burning_character",0xffffffff,0)`。

| 2023 函数 | 2023 VA/大小 | 2019 VA/大小 | 当前源文件 |
|---|---:|---:|---|
| `CBaseCombatCharacter::Precache` | `0x101d9760` / 224 | `0x104ccd90` / 192 | `basecombatcharacter.cpp` |
| `CPointCommentaryNode::Precache` | `0x1023dce0` / 167 | `0x105c6650` / 128 | `CommentarySystem.cpp` |
| `CBaseProp::Precache`（候选误标为 `CBreakableProp::Precache`） | `0x10350100` / 309 | `0x1011c410` / 320 | `props.cpp` |
| `CEnvEffectsScript::Precache` | `0x10265960` / 97 | `0x10387550` / 368 | `env_effectsscript.cpp` |
| `CPropCounter::Precache` | `0x1034ece0` / 63 | `0x1060da10` / 48 | `shared\prop_counter.cpp` |

映射说明：`0x10350100` 的 2023 函数体包含“无模型名”检查、模型预缓存、
`Metal.SawbladeStick`/`PropaneTank.Burst`，与当前 `CBaseProp::Precache` 一致；
`CBreakableProp::Precache`（`props.cpp:1662`）另有自身逻辑。因此改为在
`CBaseProp::Precache` 增加粒子预缓存，`CBreakableProp` 通过基类调用继承该预缓存。

## 二、改动

- `basecombatcharacter.cpp`：`CBaseCombatCharacter::Precache` 在 `BaseClass::Precache()` 后、音效前补 call；
- `CommentarySystem.cpp`：`CPointCommentaryNode::Precache` 在 `BaseClass::Precache()` 前补 call；
- `props.cpp`：`CBaseProp::Precache` 在 `BaseClass::Precache()` 前补 call；
- `env_effectsscript.cpp`：`CEnvEffectsScript::Precache` 在 `BaseClass::Precache()` 后补 call；
- `shared\prop_counter.cpp`：`CPropCounter::Precache` 在 `BaseClass::Precache()` 前补 call。

补丁：

- `work\src_backfill\v14_basecombatcharacter_burning.patch`
- `work\src_backfill\v15_CommentarySystem_burning.patch`
- `work\src_backfill\v16_props_burning.patch`
- `work\src_backfill\v17_env_effectsscript_burning.patch`
- `work\src_backfill\v18_prop_counter_burning.patch`
- 组合：`work\x64test\v14_v18_burning\v14_v18_burning_combined.patch`

## 三、构建与验证

- v143 server 构建成功：`SERVER_EXIT=0`，0 个 error；5 个源文件均重编。
- 新 `server.dll`：13,130,240 字节，SHA-256
  `aeed6ab27fca3fd50dbadffd786bdd441d5a7594c2cbf6a7890c1df950a0eeae`。
- 上一版 `server.dll`（`add0e421...`）已备份为
  `csgo\bin\x64\server.dll.bak_preV14Burning_20261215`。
- 字符串计数说明：`burning_character` 在旧 DLL 中已经存在（旧=1、新=1），
  来自其他编译单元/链接合并，因此本轮不能像 V11/V12 那样用 0→1 计数证明新调用；
  验证依据为 2023 反编译调用、源码改动及构建通过。
- 本地 `de_dust2` 40 秒进图存活；`Engine Error`=0、`Late precache`=0；
  `Failed to load models` 保持 2；`PrecacheScriptSound` 保持 3（仍为报告 133 的
  `Survival.VO.Taunt4a` 数据缺口）；日志未出现 `burning_character`。

## 四、边界

- 本轮只补齐 5 个函数中的 `burning_character` 粒子预缓存调用；
  `CEnvEffectsScript::Precache` 的 2023 函数结构（97 字节 vs 2019 368 字节）与其他
  生命周期差异未逐行还原；`CPropCounter` 候选置信度为 `C_single_anchor`，但反编译已确认该调用。
- 没有实际触发燃烧角色粒子/相关死亡流程，粒子预缓存运行时未单独验证。
- 既有 V1–V10 待办与 V11+ 其余候选仍未完成；目标保持 active。
- 官方安装、VPK、`vmtcache.txt` 未改；无残留游戏进程。

## 五、产物

- `work\x64test\v14_v18_burning\server.dll`、`server.pdb`、`server_build.log`
- `work\x64test\v14_v18_burning\client_console_v14v18_local_20261215.log`
- `work\x64test\v14_v18_burning\v14_v18_burning_combined.patch`
- `work\x64test\v14_v18_burning\v14_v18_burning_evidence.txt`
