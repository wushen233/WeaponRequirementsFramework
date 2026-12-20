# Weapon Requirements Framework 项目规则

遵循 `E:\Workspaces\FO4\AGENTS.md`、`E:\Workspaces\AGENTS.md`、`README.md` 和 `CONTRIBUTING.md`。本文件规定 WRF 的依赖、配置、接口和运行时边界。

## 构建与依赖

- 使用项目 `xmake.lua`、`scripts/build.ps1` 和 `xmake-requires.lock` 规定的工具链与依赖。锁文件变更必须单独说明原因和影响。
- DLL、配置、MCM、翻译、接口头文件和安装包按联合交付清单验收。
- 构建、自动化测试、离线记录检查和游戏内验证分开报告。

## 接口与兼容性

- WRF 与 Item Integration Framework、MCM、插件记录和 UI 卡片的接口变更必须记录兼容性影响。
- 保持配置路径、翻译键、默认值和回退行为可追踪。删除或迁移配置前先更新文档和恢复路径。
- 不把旧版或 legacy 分支的测试结果推广到 2.0 实现。

## 当前工作区边界

- 保留现有配置迁移、翻译、脚本和源码修改。不得恢复或清理当前删除的配置文件。
- 报告源码提交、依赖锁身份、构建命令、产物路径、哈希和实际验证结果。
- 部署到 MO2、游戏目录或远程分支必须有当前任务明确授权。
