# 214 · V93：ExoJump 落地体力 0.75 倍率

- 日期：2026-12-16
- 关联：报告 213（V92 ExoJump 体力消耗）
- 状态：**在 `OnLand` 中按 2023 逻辑：ExoJump 且处于蹲伏/下蹲状态时，落地体力消耗乘以常数 0.75。**

## 2023 依据

- 2023 `OnLand` 对应函数 `0x103FD910` 中，当玩家 `m_bHasExoJump` 且
  `( IN_DUCK 按键 || 玩家下蹲状态 || FL_DUCKING )` 时，`local_8 *= DAT_10989A04`；
- `DAT_10989A04` 读值为 `0x3F400000` = `0.75f`。

## 改动

`cs_gamemovement.cpp` 的 `OnLand` 新增：

```cpp
if ( m_pCSPlayer->HasExoJump() && ( ( mv->m_nButtons & IN_DUCK ) || m_pCSPlayer->m_Local.m_bDucking || ( m_pCSPlayer->GetFlags() & FL_DUCKING ) ) )
{
    flStamCost *= 0.75f;
}
```

补丁：`work\src_backfill\v93_v4_exojump_land_factor.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,167,616 字节，SHA-256
  `0e4114c78bf9ce0d2bac3ad84987262aff143511a25c205d45baf101535a1d4e`；
- 新 `client_panorama.dll`：24,854,016 字节，SHA-256
  `e0e1fd0d15b52b61f3e2f98d705f38dd0c62d731acf400fe6f1832bcc09bdf1a`。
- 本地 `de_dust2` 40 秒存活；`Host_NewGame`=2、`Engine Error`=0、`Unable to localize`=0；
  `PrecacheScriptSound`=3、`Failed to load models`=2、`multiply defined`=1、
  `Too many proxies`=0。

## 边界

- 仅复现基础体能倍率；未做 ExoJump 蹲伏/落地运行时数值验证。
