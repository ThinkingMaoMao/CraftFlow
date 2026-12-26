# 开源资源与安全检查记录

## 选用的公开参考

**资源：Microsoft Prompt Flow**

- 仓库：https://github.com/microsoft/promptflow
- 许可证：MIT
- 核查时固定提交：`33a68c9d3cf349d7fdfad1f41969af27543c0406`
- 许可证文件：https://github.com/microsoft/promptflow/blob/main/LICENSE
- 许可证 SHA-256：`c2cfccb812fe482101a8f04597dfc5a9991a6b2748266c47ac91b6a5aae15383`
- 核查日期：2026-12-26

### 使用方式

本项目参考其“角色流程拆分、提示模板和运行结果分离”的公开设计思想，为 CraftFlow 设计了原创的中文多专家会诊流程：

1. 项目协调员识别问题领域；
2. 财务、采购、选品、合规专家分别读取项目事实数据；
3. 每名专家输出结论、依据与行动建议；
4. 协调员给出统一行动顺序。

CraftFlow 没有复制 Prompt Flow 的源代码，没有安装其运行库，也没有执行下载的脚本。当前专家会诊完全在 C++ 本地运行，不访问外部网络，不上传订单、报价、供应商或团队名单。

## 未采用的候选资源

核查过社区提示词仓库 `f/prompts.chat`（原 Awesome ChatGPT Prompts）。GitHub License API 返回 `NOASSERTION`，许可证边界不够清晰，因此没有复制其提示词内容，也没有引入其代码。

## 安全边界

- 只读取公开的仓库元数据、README 或许可证文本；
- 不下载、不运行仓库中的可执行文件、安装脚本、宏或 Notebook；
- 固定提交用于复现来源，避免未来内容变化；
- 第三方内容不进入运行时，不读取 API 密钥，也不发送项目数据；
- 专家结果是业务辅助分析，不替代注册会计师、律师、实验室检测或真实市场调研。

