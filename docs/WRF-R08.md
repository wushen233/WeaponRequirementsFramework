# 武器需求框架 2.0.0 R08 测试说明

本包用于本地测试，包含 WRF 本体及合并 CSF 混修面板的 Fusion HUD 界面。请等待 Fusion HUD 作者整合后再公开分发。作者审阅包无需安装。

## 安装

1. 保留对应游戏版本的 F4SE、Address Library、Fusion Framework、Fusion HUD、MCM 和 RobCo Patcher。本轮实测环境为 Fallout 4 1.10.163、F4SE 0.6.23、Fusion Framework 2.1 和 Fusion HUD 2.1。
2. 用 MO2 单独安装本包，启用 Weapon Requirements Framework.esp。停用旧 WRF 本体、WRF 旧汉化覆盖和 R01–R07 增量包。本包已有中英文 MCM，保留个人 MCM 设置。其他模组仍需的依赖请保留。
3. R02 曾附带 ConditionSystemFramework.dll。使用 CSF 时，请先确认另有支持 CSF_CardConditionFactorV1 的 CSF 2.0 版本。若该 DLL 仅来自 R02，先保留 R02 并让 R08 覆盖其 WRF DLL 和 SWF。R08 不含 CSF 本体。
4. 测试时让本包的 Interface/Fusion/PipboyTabs.swf 覆盖 Fusion HUD 和旧 CSF 界面补丁。该文件已合并两项功能。未来升级到已集成的 Fusion HUD 时停用这份测试 SWF，避免覆盖新版界面。

## 变更

- Fusion HUD 的 Pip-Boy 物品卡在状况下方显示技能和力量需求，绿色表示达标，红色表示不足。可选弹药需求单独显示。图标可使用现有图标库。
- 物品卡按伤害类型显示 WRF 技能修正和可选 CSF 耐久修正的乘积，最后一次取整。力量不足不直接降低伤害。商店、容器及其他菜单不在本轮验证范围。
- 伤害接口迁移到 Fusion Framework。WRF 2.0 不需要 IIF 或 FO4UIFramework。保留原有技能配置、公开 Papyrus 接口和 MCM 设置键。
- 移除 R07 临时逐项记录，保留常规加载和错误日志。无伤害数据的弹药卡跳过伤害刷新。

## 验证范围

R06 布局已在游戏中确认。R07 的 110 个伤害字段均与计算结果一致。R08 已进行离线构建和包内容检查，尚未进行整包游戏内测试。首次安装建议检查 MCM、库存需求行和同名物品切换。使用 CSF 时再检查混修入口。
