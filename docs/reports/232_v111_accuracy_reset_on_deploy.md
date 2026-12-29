# 232 · V111：`weapon_accuracy_reset_on_deploy` 门控

- 日期：2026-12-16
- 关联：报告 231（V110）
- 状态：**新增 2023 `weapon_accuracy_reset_on_deploy`（默认 0，RELEASE|CHEAT|REPLICATED）；`CWeaponCSBase::Deploy` 仅在 cvar 开启时强制清零 `m_fAccuracyPenalty`。**

## 依据与改动

- 2023 cvar 表：`weapon_accuracy_reset_on_deploy` 默认 `0`、flags `0x86000`（RELEASE|CHEAT|REPLICATED），
  help “On deploy, forcibly reset weapon accuracy to zero.”；
- 原 2019 源码在 `CWeaponCSBase::Deploy` 中无条件执行 `m_fAccuracyPenalty = 0.0f`；
- 新增 cvar，并将该赋值包入 `if ( weapon_accuracy_reset_on_deploy.GetBool() )`。

补丁：`work\src_backfill\v111_v4_accuracy_reset_on_deploy.patch`。

## 验证

- v143 server/client_panorama 构建均 `MSBUILD_EXIT=0`。
- 新 `server.dll`：13,187,584 字节，SHA-256
  `4bcf85f5e7794a84c60c5848388844661e22ddcb39834a7ed0d165ac34656fe4`；
- 新 `client_panorama.dll`：24,855,552 字节，SHA-256
  `2ac02ce6f8fecb3baf1d5bfe34c39080c66be2d354d7e39288903d52401fec94`。
- 专用服务器 RCON `find weapon_accuracy_reset_on_deploy` 显示 `= "0" game cheat replicated` 及 2023 help 文本。

## 边界

- 只做 Deploy 时的 accuracy 清零门控；未做切枪/开火精度变化的运行时验证。
