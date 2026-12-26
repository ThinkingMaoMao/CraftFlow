# CraftFlow

**面向演唱会应援棒、小卡和派对用品外贸业务的 AI 智能订单协同与交付系统**

CraftFlow 是一个使用 C++17、面向对象方法、Qt 6 Widgets 和文件持久化实现的 Windows 桌面系统。它以“出口项目”为主线：先定义应援棒、小卡或派对用品项目，再由 AI 行动规划生成带负责人和期限的任务，随后进入供应商、报价、合规和交付追踪。所有业务页面都读取顶部的“当前项目”。

> 当前版本：`0.1.0`  
> 开发小组：王若枫及协作成员  
> 技术栈：C++17、Qt 6 Widgets、CMake、MSVC 2022

![项目总览](docs/screenshots/01-dashboard.png)

## 一、已实现功能

- **项目总览**：项目总数、进行中和已完成数量；全部项目按阶段和目标日期排序，可搜索切换、单击查看或双击进入交付详情，并显示项目总负责人、下一任务负责人、任务进度和数据来源。
- **项目立项**：新建出口项目，定义客户、国家、产品、数量、预算、目标交期、定制规格、复杂度、认证/版权备注和项目负责人。
- **业务品类**：应援棒、照片小卡、派对用品、应援礼盒、徽章挂件和其他周边；示例包含发光模式、镭射覆膜、EN71/CE/RoHS、原创素材授权和粉丝礼盒组装要求。
- **AI 行动规划**：围绕当前项目建立或删除多个专家对话；财务、采购、选品、合规专家使用内置离线规则分析当前事实数据，并可生成带负责人、期限、状态和来源的任务，也可删除当前项目。
- **供应商与采购**：维护供应商能力和资格，按当前项目计算匹配分与理由；显示每个供应商的数据来源。
- **报价与成本**：只分析当前项目的多家供应商报价；多币种折算、延期风险、推荐分和中选操作。
- **交付与追踪**：显示产品、客户、数量、规格、已选供应商和项目总负责人；可编辑项目、增删改任务、标记完成并最终确认或重新打开项目。
- **1–10 人共享项目团队**：独立“团队与负责人”页面管理成员、角色、对接方向和启用状态；默认成员为王若枫、陈凌霄、小a、小b，并显示每人负责的项目、已完成/待办任务和按年度季度分类的业绩。
- **数据来源与导入**：可以导入客户询盘/出口项目、供应商档案和供应商报价 CSV；导入前校验，导入后保存“阿里国际站导入、CRM 导入、CSV 导入”等来源标签。
- **系统设置 · 风险模型验证**：使用固定随机种子进行 80% 训练 / 20% 测试切分，对比透明规则基线与朴素贝叶斯模型，展示准确率、精确率、召回率、F1 和混淆矩阵。
- **风险模型解释**：每条预测显示延期概率、风险等级、关键原因和人工协同建议，系统不会自动修改业务数据。
- **文件持久化**：项目、供应商、报价、任务、团队、专家会话和消息使用 `CRAFTFLOW_V2` 版本化 CSV 和 C++ `std::ifstream` / `std::ofstream` 保存。
- **异常与恢复**：处理非法输入、文件打开或写入失败、CSV 格式错误、引用缺失、模型未训练、模型字段越界等问题；保存时先生成临时文件并保留 `.bak` 备份。

## 二、快速运行

### 方式一：直接运行发布版

打开：

```text
dist\CraftFlow\CraftFlow.exe
```

发布目录包含 Qt 运行库和示例数据，不需要目标电脑另行安装 Qt，也不要求配置系统 PATH。

### 方式二：从源代码构建

环境要求：

- Windows 10/11 x64
- Visual Studio 2022，包含“使用 C++ 的桌面开发”
- CMake 3.21 或更高版本
- Qt 6.8.3 MSVC 2022 64-bit

示例：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

脚本默认寻找：

```text
C:\Qt\6.8.3\msvc2022_64
```

如果 Qt 安装位置不同，可以执行：

```powershell
.\scripts\build.ps1 -QtPrefix "D:\Qt\6.8.3\msvc2022_64"
```

生成的程序位于：

```text
build\cmake-release\bin\Release\CraftFlow.exe
```

运行核心测试：

```powershell
.\scripts\test.ps1
```

重新生成免安装发布包：

```powershell
.\scripts\package.ps1
```

## 三、操作说明

1. 在“项目立项”点击“新建订单（询盘）”，创建应援棒、小卡或派对用品出口项目，并指定项目负责人。
2. 在窗口右上角选择“当前项目”；之后 AI、供应商、报价和交付页面都会围绕这个项目工作。
3. 打开“AI 行动规划”，选择专家讨论，或点击“为当前项目生成行动清单”自动创建带负责人和期限的任务。
4. 在“供应商与采购”查看当前项目的候选供应商匹配分和数据来源。
5. 在“报价与成本”录入、导入并比较当前项目的多家供应商报价。
6. 在“交付与追踪”更新每个任务的负责人、状态和完成情况。
7. 在“团队与负责人”管理 1–10 名共享成员，并查看每人负责的项目和任务数量。
8. 在“数据来源与导入”导入阿里国际站/CRM 导出的真实 CSV；模板位于 `docs/import_templates`。
9. 在“系统设置”运行风险模型验证；该页面不参与日常业务流转。
10. 通过“文件 → 检查本地数据是否完整”检查 CSV 和跨文件引用；通过“文件 → 打开数据目录”查看持久化文件。

## 四、数据目录

发布版首次运行时自动把 `data\seed` 复制到 `data\runtime`。用户的增删改结果只写入 `runtime`，不会修改示例种子。

持久化文件：

```text
data\runtime\orders.csv
data\runtime\suppliers.csv
data\runtime\quotes.csv
data\runtime\milestones.csv
data\runtime\team_members.csv
data\runtime\expert_sessions.csv
data\runtime\expert_messages.csv
data\runtime\risk_training.csv
data\runtime\imports\
```

每个文件首列带有 `CRAFTFLOW_V2` 格式版本标识。项目、供应商、报价和任务都有 `source` 来源字段；项目还保存负责人和外部询盘编号。CSV 编码器支持中文、逗号、引号和单元格内换行。写入采用 `.tmp → 正式文件` 替换，并保留上一版本 `.bak`。

真实导入文件只应保存在本机 `runtime/imports`，不能提交 Git。系统不保存阿里国际站密码或 Cookie，也不爬取平台后台。

固定演示汇率为：

- `1 CNY = 1/7.20 USD`
- `1 EUR = 1.08 USD`

汇率仅用于课程系统的透明演示，不代表实时金融数据。

## 五、面向对象设计

主要类及职责：

| 类 | 职责 |
|---|---|
| `RfqOrder` | 表示跨境定制询盘并验证核心字段 |
| `Supplier` | 表示供应商能力、交期和履约档案 |
| `Quotation` | 表示报价并计算订单总成本 |
| `Milestone` | 表示打样、生产、质检、运输等交付节点 |
| `TeamMember` | 表示 1–10 人共享项目中的成员、角色与负责方向 |
| `RiskPredictor` | 风险预测抽象接口 |
| `RuleRiskPredictor` | 透明规则基线 |
| `NaiveBayesRiskPredictor` | 训练和运行朴素贝叶斯分类器 |
| `DatasetEvaluator` | 固定划分训练集和测试集并计算指标 |
| `ExpertAdvisor` 及具体专家 | 财务、采购、选品、合规和协调专家的多态分析接口与实现 |
| `ExpertTeamEngine` | 根据问题自动选择或指定专家，并汇总专家会诊结果 |
| `SupplierRecommendation` | 封装供应商匹配结果和理由 |
| `CraftFlowService` | 协调订单、供应商、报价和里程碑业务规则 |
| `DataImportService` | 解析并校验阿里国际站/CRM 导出的项目、供应商和报价 CSV |
| `FileRepository` | 使用文件流加载、校验、备份和保存数据 |
| `MainWindow` | 组织业务页面，不包含底层文件格式实现 |
| `ExpertWorkspace` | 左侧项目/对话树、专家选择、本地分析结果和团队管理入口 |
| `TeamPage` | 1–10 人团队维护及成员负责任务统计 |
| `DataImportPage` | 选择真实数据文件、记录来源、归档本机副本并显示逐行错误 |
| `FileRepository` 的 CSV 错误处理 | 对列数、字段类型、日期、币种、引用关系和越界值显式检查 |

继承与多态的实际调用关系：

```cpp
std::unique_ptr<RiskPredictor> predictor =
    std::make_unique<NaiveBayesRiskPredictor>();
predictor->train(trainingRecords);
RiskResult result = predictor->predict(order, quote, supplier);
```

业务层只依赖 `RiskPredictor` 抽象接口，可以切换规则模型和统计模型。测试程序通过 `std::unique_ptr<RiskPredictor>` 分别调用两个实现，验证动态分派。

## 六、异常处理

异常基类为 `CraftFlowException`，四个具体分支：

- `ValidationException`：空字段、负数、日期、复杂度、币种和业务引用错误。
- `StorageException`：文件无法打开、无法写入、复制示例数据失败。
- `ImportException`：版本、列数、数字、日期、标签、重复编号或非法引用错误。
- `ModelException`：训练数据不足、两类样本缺失、模型未训练或特征越界。

界面层在统一入口捕获异常并给出中文提示；测试程序验证负数输入和模型特征越界会抛出预期异常。对容器和 CSV 行先检查长度再访问，避免依赖 C++ 未定义越界行为。

## 七、AI 与数据评测说明

系统当前实现的是可离线、可复现、可解释的轻量机器学习，而不是伪装的在线大模型：

- 输入特征：交期缺口、定制复杂度、历史准时率、订单数量 / 起订量比例。
- 模型：带拉普拉斯平滑的朴素贝叶斯分类器。
- 基线：透明规则预测器。
- 切分：随机种子 `20261226`，80% 训练、20% 独立测试。
- 正类：发生延期。

内置 `risk_training.csv` 是固定生成的教学评测数据，可用于验证代码流程和模型指标，但不能冒充真实行业准确率。后续导入公开数据前，必须完成许可证、字段、隐私和来源核查，详见 [docs/DATASET.md](docs/DATASET.md)。

当前内置样本上的实测结果：

| 模型 | 准确率 | 精确率 | 召回率 | F1 |
|---|---:|---:|---:|---:|
| 透明规则基线 | 88.2% | 84.6% | 100.0% | 0.917 |
| 朴素贝叶斯 | 82.4% | 90.0% | 81.8% | 0.857 |

该结果说明在小规模教学数据上规则基线仍然有竞争力。系统保留这一对照，用于讨论数据规模、特征表达和模型选择的限制。

![AI 专家团队会诊](docs/screenshots/05-expert-team.png)

## 八、课程要求对应

| 课程要求 | 实现位置 |
|---|---|
| 5 个以上职责清晰的类 | `src/core`、`src/infra`、`src/ui` |
| 继承与多态 | `RiskPredictor` 及两个具体子类 |
| 文件流持久化 | `FileRepository.cpp`，使用 `std::ifstream` / `std::ofstream` |
| 非法输入、文件、越界异常 | 四个异常子类、CSV 边界检查和单元测试 |
| 真正的图形界面 | Qt 6 Widgets 窗口、菜单、按钮、表格、组合框和对话框 |
| Git 历史与协作 | 仓库分阶段提交并托管；两人协作时各自完成实际提交 |

## 九、目录结构

```text
CraftFlow/
├─ CMakeLists.txt
├─ data/seed/
├─ docs/
├─ scripts/
├─ src/
│  ├─ core/
│  ├─ infra/
│  └─ ui/
├─ tests/
├─ dist/CraftFlow/        # 打包后生成
└─ build/                 # 构建后生成
```

第三方依赖只有官方 Qt 6 基础模块和 MSVC 运行库。项目没有下载或复制来源不明的 GitHub 算法、界面模板或可执行文件。

专家团队结构化提示流程参考了 Microsoft Prompt Flow（MIT）的公开设计思想；核查记录、固定提交和许可证哈希见 [docs/OPEN_SOURCE_RESOURCES.md](docs/OPEN_SOURCE_RESOURCES.md)。没有复制或执行该仓库代码，专家逻辑和中文提示均为本项目原创实现。

