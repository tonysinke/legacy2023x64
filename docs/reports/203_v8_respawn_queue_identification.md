# 203 · V8 前置：`+0x7E0` 向量确认为生存模式重生队列

- 日期：2026-12-16
- 关联：报告 199（Kill3 预缓存）、V8 OnPlayerKilled 残项
- 状态：**确认 `CSurvivalGameRules+0x7E0` 的 16 字节条目向量是 2023 生存模式重生计时队列；V8 的 Demoted 循环与 Kill3 音效都依赖该新队列，尚未实现。**

## 证据

- 2023 函数 `0x1056E9D0` 会检查重生冷却并调用 `0x1055FFD0`/CUtlVector 相关路径向
  `CSurvivalGameRules+0x7E0` 插入条目；
  - 条目字段：`+0x0` float 时间，`+0x4` int 玩家 entindex，`+0x8` int 状态，`+0xC` byte 标志；
  - 该函数同时创建 `show_survival_respawn_status` 事件，loc_token 为
    `#Survival_Respawn_Countdown` / `#Survival_Respawn_Cooldown_Too_Long`。
- `0x10568930`（`CSurvivalGameRules::OnPlayerKilled`）的 Demoted 循环读取同一个向量：
  - 条目状态为 0、玩家有效且条件满足时，发送 `UI.ArmsRace.Demoted` 与
    `show_survival_respawn_status` / `#Survival_Respawn_Unavailable`；
- `0x10566790` 处理该向量时，可触发 `UI.ArmsRace.Kill3`。
- 向量辅助函数：
  - `0x10563E20`：按 entindex 查找；
  - `0x1056E8F0`：反向查找；
  - `0x1056E950`：移除。

## 含义

- V8 剩余的 Demoted 循环和 2023 Kill3 音效不是普通的 ArmsRace 队长列表，而是
  **2023 新增的生存模式重生计时/队列功能**；
- 要完整对齐，需要在 `CSurvivalGameRules` 增加该队列及插入、按时间处理、玩家死亡时的 Demoted/取消逻辑；
  本轮未实现。
- 报告 199 的 `UI.ArmsRace.Kill3` 预缓存仍有效，但触发仍缺失。

## 边界

- 本轮无源码修改、无构建；仅补充 V8 逆向结论，目标保持 active。
