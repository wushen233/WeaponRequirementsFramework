# WRF 2.0 R09

R09 为切换至 Fusion Settings 前的构建基线。安装时选择一个包。Full-Test 包含 R08 的联合界面，Core 依赖已整合的 Fusion HUD。保留 F4SE、Address Library、Fusion Framework、Fusion HUD、RobCo Patcher 和 MCM。启用 Weapon Requirements Framework.esp。使用 CSF 时安装 R101，停用 R01 至 R08 增量及旧 CSF DLL 覆盖包。

本版移除 IIF 旧回调和配置，核对授权与源码包。独立源码验证使用锁定的 CommonLibF4、导出的 Fusion 头文件和消费端源码、外部 FusionFramework.lib 及现有 xmake 缓存。未进行整包游戏测试。
