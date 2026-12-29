# 121 · C9 规避：extra-pak 小写 Olezen 材质覆盖（m4a4_sil）

- 日期：2026-12-15
- 关联：报告 119/120（C9 根因）
- 状态：**已交付并验证一个可选资源级规避方案：把小写路径的 Olezen `m4a4_sil` 材质放入 `extra-pak/csgo/custom/olezenfix`。测试运行中 `m4a4_sil` 的 not found 告警从 1→0。C9 根因仍未修复；`m4a4`、`5` 两个官方 VPK 中不存在的材质引用仍会告警。**

## 一、背景

- 报告 120 已确认预编译 `vpklib.lib` 会将相对路径及目录/文件名转小写，导致官方 2023 VPK 中 `materials/models/weapons/Olezen/m4a4/m4a4_sil.*` 无法被 2019 引擎加载。
- 官方 `pak01_dir.vpk` 仅有 `m4a4_sil.vmt`、`m4a4_sil_d.vtf`、`m4a4_sil_exp.vtf`、`m4a4_sil_n.vtf`（全部位于首字母大写的 `Olezen` 目录下）。`m4a4`、`5` 这两个材质名在 `pak01`、`pakxv_audiochinese`、`pakxv_lowviolence`、`pakxv_perfectworld`、`platform_pak01` 等所有官方 VPK 中都不存在。
- `gameinfo.txt` 的 SearchPaths 中 `"game+mod" "|gameinfo_path|custom/*"` 位于 VPK 之前，因此可以使用 `csgo/custom/<addon>` 松散资源覆盖路径，而不改官方 VPK 或官方 DLL。

## 二、交付物

- 路径：`extra-pak/csgo/custom/olezenfix/`
  - `materials/models/weapons/olezen/m4a4/m4a4_sil.vmt`
  - `materials/models/weapons/olezen/m4a4/m4a4_sil_d.vtf`
  - `materials/models/weapons/olezen/m4a4/m4a4_sil_exp.vtf`
  - `materials/models/weapons/olezen/m4a4/m4a4_sil_n.vtf`
  - `PROVENANCE.txt`（来源/哈希/限制说明）
- 内容由 `tools/vpk_extract.py` 从官方 `pak01_dir.vpk` 的 `Olezen/m4a4/` 目录按原始字节提取，再放到小写路径；VMT/VTF 自身字节未改。
- 文件哈希：
  - `m4a4_sil.vmt` 625 字节，SHA-256 `68230c4c8b010f23af69cc8b590557810681c5b1735252f252efbeb222fb8ce0`
  - `m4a4_sil_d.vtf` 22,369,872 字节，SHA-256 `75d7f804ea4d77ddb55ce5e207b89ff0c64ed95e0451d8fa98bce34c69b54626`
  - `m4a4_sil_exp.vtf` 16,777,439 字节，SHA-256 `3194bc3de4cfb83b60260df6a4235a00763e9500b86561ac3ef25ab43e3e896e`
  - `m4a4_sil_n.vtf` 22,369,844 字节，SHA-256 `83ba7667e53802699a54027655406fa0ada1540860635cde480f887c7fcb9707`
- 合计约 61.5 MB，作为可选覆盖层交付；不需要时可只删除/不部署该目录。

## 三、部署方式

- 将 `extra-pak/csgo/custom/olezenfix/` 按相对路径复制到 Legacy 安装的 `csgo/custom/olezenfix/`。
- 前提：部署了含 `custom/*` 搜索路径的 `extra-pak/csgo/gameinfo.txt`（现有部署已包含）。
- 不需要修改 `pak01_*.vpk`、官方 DLL、官方 `materials` 目录或 vmtcache。

## 四、验证

- 测试运行 `D:\csgo_x64test_dsh\csgo\custom\olezenfix` 放入相同文件，执行 `+map de_dust2` 40s：
  - 日志 40,666 字节；`Host_NewGame` 2、`de_dust2` 8、`Engine Error` 0、`Couldn't load VMT keyvalues` 0；
  - `weapons\v_rif_m4a1.mdl : material "models/weapons/olezen/m4a4/m4a4_sil" not found` 由 **1→0**；
  - 仍保留 `models/weapons/olezen/m4a4/m4a4` 与 `models/weapons/olezen/m4a4/5` 两条 not found（官方所有 VPK 均无这两个材质）；
  - 未出现 `m4a4_sil_*` 贴图加载失败；本轮 `Original material not found` 计数为 0，但该告警与自定义涂装路径相关，不能据此认定已修复。
- 源码/运行时二进制本轮未改；官方安装保持只读，官方 VPK 与 vmtcache 未改。

## 五、边界与下一步

- 这是针对 `m4a4_sil` 的资源级规避，不解决 C9 对其它混合大小写 VPK 条目的影响；也不解决问题根源。
- `m4a4`、`5` 可能是模型占位/运行时替代槽，当前不伪造别名材质；需进一步确认模型/官方 2023 客户端行为。
- C9 的完整修复仍需重建或替换 `vpklib.lib`（受 `src/lib` 规则限制，需用户决定）；C10 启动间歇崩溃仍未定位。
- 目标“23版x64全面补齐”尚未完成，保持 active。

## 六、产物

- `work\fullbuild\csgo_legacy\extra-pak\csgo\custom\olezenfix\`（4 个官方材质文件 + `PROVENANCE.txt`）
- `work\x64test\olezenfix\console_after_olezenfix_20261215.log`
- `work\x64test\olezenfix\` 覆盖测试记录
- `tools\vpk_extract.py`（VPK v2 提取工具）
