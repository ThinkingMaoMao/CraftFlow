# CraftFlow 课程验收与规则说明

## 一、课程目标对应关系

| 课程目标 | 实现与证据 |
|---|---|
| 5 个以上职责清晰的类 | 实体、服务、策略、仓储、异常和 Qt 组件共 30 余个类；核心职责见 `docs/diagrams/class_diagram.png` |
| 综合使用继承与多态 | `RiskPredictor` 的规则/朴素贝叶斯实现、`ExpertAdvisor` 的五类专家实现、`CraftFlowException` 的四类异常实现 |
| 文件流持久化 | `FileRepository` 使用 `std::ifstream`/`std::ofstream` 读写 10 类 `CRAFTFLOW_V7` CSV，包含 `.tmp`、`.bak` 与恢复 |
| 异常处理 | 非法输入、文件打开/写入、CSV 行与值域越界、模型未训练和特征越界均抛出具体异常 |
| 真正的 GUI | Qt 6 窗口、菜单、滑块、按钮、列表、表格、对话框、自绘图表和点击音效 |
| Git 协作 | GitHub 提交记录、双成员历史、README 与课程文档 |

## 二、规则和模型参考及作用

### 供应商匹配

规则来源为供应商能力、起订量、历史履约、交期、响应和资质六项业务数据，全部字段都保存在版本化 CSV 中。匹配分用于排序候选供应商，并把每个得分理由直接展示给用户，避免不透明的供应商推荐。

### 报价推荐

同项目报价组内对成本和交期做归一化，再与供应商分、风险得分按 42%、28%、16%、14% 加权。成本、交期和风险都来自当前项目的真实输入，不写死推荐供应商。

### 风险模型

风险模型参考通用贝叶斯分类与拉普拉斯平滑方法，特征为交期缺口、定制复杂度、历史准时率和数量/MOQ 比例。透明规则基线提供业务阈值解释，朴素贝叶斯模型用于教学对照；二者通过相同 `RiskPredictor` 接口输出概率、等级、原因和建议。

### AI 专家

财务、采购、选品、合规和协调员专家的职责划分参考 Microsoft Prompt Flow（MIT）公开的角色编排与模板分离思想，但本项目未复制其源代码或运行库。五类专家使用 C++ 本地规则读取项目事实数据，输出结论、依据、限制和行动顺序。

## 三、自动化测试证据

- 核心测试输出：`All CraftFlow core tests passed.`
- 界面走查输出：`Workflow checks passed: sound file, pending delivery guard, simulation refresh, supplier recommendations, quotations, team activities`
- 覆盖内容：登录注册、领域校验、未立项边界、报价/任务持久化、模型越界、CSV/API 导入、连续两次月度模拟替换、全部主页面与主要弹窗。

## 四、参考来源

1. Qt 6 官方文档：<https://doc.qt.io/qt-6/>
2. Microsoft Prompt Flow（MIT）：<https://github.com/microsoft/promptflow>
3. Prompt Flow 许可证：<https://github.com/microsoft/promptflow/blob/main/LICENSE>
4. C++ 标准库与文件系统说明：<https://en.cppreference.com/w/cpp>
5. 朴素贝叶斯分类与拉普拉斯平滑通用教材方法，具体特征离散化与实现为本项目原创。
