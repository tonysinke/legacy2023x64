# 94 · 2019↔2023 server 调用图传播匹配（overlay v2）

- 日期：2026-12-15
- 前置：[93_2019_2023_server_function_matching.md](93_2019_2023_server_function_matching.md)（3,697 个字符串锚点匹配）
- 目的：用直接调用图扩大 2023→2019 函数身份覆盖；同时用“未参与传播的 93 号字符串匹配”做回测，筛掉不可靠的扩展规则。
- 性质：只读二进制；产物在本工作区。

## 一、方法

1. 用 capstone 在 2019 参考 DLL 和 2023 server.dll 上提取每个函数的**直接 call 目标**（仅直呼指令，不含 vtable/间接调用）。两侧直呼指令分别 196,415 / 112,361 条。
2. 以 93 号 overlay 为种子映射 `M: 2019VA → 2023VA`，做两类传播：
   - **正向（callee）**：2019 函数 i 的直接被调函数中，已被 M 覆盖的映射到 23 地址，得到“已匹配被调集合”；候选 23 函数 j 必须直接调用这些地址。要求共享被调数 ≥2、被调 precision/recall ≥0.5。
   - **反向（caller）**：2019 函数 i 的直接调用者中已被 M 覆盖的映射到 23 调用者；与 23 函数 j 的真实调用者集合比对。要求共享调用者 ≥2、precision/recall ≥0.5、函数大小比 ≥0.5（抑制明显的错配）。
3. 每轮做双向最优（mutual best）+ 更高阈值的贪心补齐；加入新匹配后再迭代，直到无新增。

## 二、结果

种子：93 号的 3,697 对（A 2,029 / B 438 / C 1,230）。

| 传播 | 迭代 | 新增对 | 经过大小/合并过滤后 |
|---|---:|---:|---:|
| 正向 callee（全部种子） | 7 轮 | 106 | 98（size_ratio≥0.5 保留 99，跨源冲突/去重后 98） |
| 反向 caller（全部种子，shared_callers≥2，size_ratio≥0.5） | 6 轮 | 478 | 475 |

合并规则：同一对去重；同一个 19 地址被两个传播方向指到不同 23 地址视为冲突，双方都丢弃。实际出现 **1 个 19 VA 冲突**（`0x10206f80 ?UnlinkFromParent@@YAXPAVCBaseEntity@@@Z`：正向给 `0x103054c0`，反向给 `0x102c53d0`）和 2 对重叠，冲突双方已丢弃。

**overlay v2 总计 4,270 对一对一函数**（`server23_name_overlay_v2.csv`）：

| confidence | 数量 | 来源 |
|---|---:|---|
| `A_unique_string` | 2,012 | 93 号字符串锚点，两侧唯一串 |
| `A_hash_sequence` | 17 | 93 号哈希/串匹配 |
| `B_multi_anchor` | 438 | 93 号多锚点 |
| `C_single_anchor` | 1,230 | 93 号单锚点 |
| `D_callprop_forward` | 98 | 本次调用图正向传播 |
| `D_callprop_caller` | 475 | 本次调用图反向传播 |

覆盖：4,270 / 87,197（2019 游戏函数 4.9%）；4,270 / 29,811（2023 函数 14.3%）。`D_*` 是**候选身份**，不是已确认事实；使用优先级 A > B > C > D。

## 三、回测与阈值证据

用仅 A 级种子（2,029）启动传播，用 93 号 B/C 共 1,668 对字符串匹配做“隐藏集”：

| 规则 | 新增 | 命中隐藏集 | 与隐藏集冲突 |
|---|---:|---:|---:|
| 正向，shared_callees≥2 | 64 | 12 | 3 |
| 反向，shared_callers≥2，size_ratio≥0.5 | 331 | 31 | 10 |
| 反向，shared_callers≥1（已弃用） | 2,045 | 94 | 83 |

结论：

- `shared_callers=1` 时会大量出现“一个已匹配 caller 把同一 caller 下的未匹配函数随便配对”的噪声：新增 2,045 对，与隐藏字符串匹配冲突 83 个，已弃用。当前采用 `shared_callers≥2` + precision/recall + size_ratio 的更严格规则。
- 回测命中率低不等于传播错误：大部分隐藏函数可能根本没有已匹配的 caller/callee；但 10 个 caller 冲突说明严格规则仍有错配，D 级只能作候选。
- 正向的 106 对里 size_ratio<0.5 的 7 对已滤掉；反向已强制 size_ratio≥0.5。

## 四、局限

1. 2019 侧函数边界仍来自 MAP 的 `f` 符号间隔（非 PDB 精确函数记录），且参考构建带 83 个隔离 stub。
2. 只使用直接 call；vtable/间接调用、数据引用、常量特征尚未纳入。
3. 2019 与 2023 的编译工具链、内联和优化不同，调用图并不完全同构；size_ratio 只能挡明显错配。
4. 回测中的“隐藏集”是 93 号字符串匹配，B/C 本身也可能含错；冲突只说明两份证据至少一份错，不直接判定谁错。
5. 客户端 `client.dll` 尚未跑同一套传播。

## 五、下一步

1. 对 93 号 A 级字符串差异候选逐项核对 2019 源码 + 2023 反编译，产出具体行为差异清单（优先 `CCSPlayer::Precache`、`CCSGameRules::LoadRoundDataInformation`、`CCSPlayer::HandleRadioAliasCommands`、`CInventoryManager::Init`、`CCSGameRules::ScorePlayerKill`）。
2. 用 Ghidra Version Tracking / BSim 或更完整的函数边界（PDB）重做结构相似度，以提高无字符串函数覆盖率并降低 D 级噪声。
3. 把验证过的函数差异回填 2019 源码副本，再进入 x64 构建与实机加载验收。

## 六、产物

- `work\server23_name_overlay_v2.csv`：4,270 行（推荐使用；D 级只作候选）
- `work\callprop_allS_matches.csv` / `work\callerprop_allS2z05_matches.csv`：两种传播的新增明细
- `work\server_match_stats.json`、`work\callprop_*_summary.json`、`work\callerprop_*_summary.json`：统计
- 脚本：`scripts\extract_calls.py`、`scripts\propagate_match.py`、`scripts\propagate_callers.py`、`scripts\build_overlay_v2.py`
