# WRF 2.0 R17

停用旧版 WRF 和旧增量包，保留 F4SE、Address Library、Fusion Framework、Fusion HUD 和 RobCo Patcher。启用 Weapon Requirements Framework.esp。联用 CSF 时安装 R101，停用旧 CSF DLL 覆盖包。

Full-Test 包含 CSF 和 WRF 联合界面，测试时让此包的 PipboyTabs.swf 优先。Core 适用于已整合该界面的 Fusion HUD。二选一。

进入 Fusion Settings 的 WRF 页面设置选项。首次使用采用内置默认值，请重新设置。旧 MCM 配置不会被读取或删除。保存位置为 Data/F4SE/Plugins/WeaponRequirementsFramework.toml，安装包不包含个人配置。

R17 包含 R16 的装备查询变更。主武器优先取右手，无有效武器时取左手。共享同一实例的两个装备堆栈按库存顺序匹配，重新排序后所对应的手可能互换。力量变化后，在下一次玩家更新时重新计算需求差额和移动限制。

已有 R15 完整环境可直接使用 R17 增量包。调试模式下检查日志中的 Fusion strength listener、status 和 PA attack。保持装备不变，让临时力量加成跨过需求阈值并结束，观察冲刺限制能否自行解除和恢复。
