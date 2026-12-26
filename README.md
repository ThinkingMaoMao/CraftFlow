# CraftFlow

**面向演唱会应援棒、小卡、礼盒和派对用品外贸业务的 AI 智能订单协同与交付系统**

CraftFlow 是一个使用 **C++17、Qt 6 Widgets、面向对象方法、文件流持久化和异常处理** 完成的 Windows 桌面系统。系统以客户询盘型出口项目为主线，将询盘评估、正式立项、AI 专家分析、供应商匹配、采购决策、正式报价、风险预测、交付追踪和团队复盘连接成完整业务闭环。

> 课程版本：`0.1.0`  
> 开发方式：2 人协作  
> 技术栈：C++17、Qt 6.8.3、CMake、MSVC 2022  
> 数据方式：版本化 CSV、授权 CSV/HTTPS 导入、可替换月度模拟

## 一、课程要求完成情况

| 课程要求 | CraftFlow 的实现证据 |
|---|---|
| 5 个以上职责清晰的类 | 实体、服务、策略、仓储、异常和 Qt 组件共 30 余个类，见 `src/core`、`src/infra`、`src/ui` |
| 综合使用继承与多态 | `RiskPredictor` 派生规则/朴素贝叶斯模型；`ExpertAdvisor` 派生五类专家；`CraftFlowException` 派生四类异常 |
| 文件流持久化 | `FileRepository` 使用 `std::ifstream` / `std::ofstream` 读写 10 类 `CRAFTFLOW_V7` CSV，临时文件、备份和恢复完整 |
| 异常处理 | 覆盖非法输入、文件打开/写入失败、CSV 列数与值域越界、模型未训练与特征越界 |
| 真正的 GUI | Qt 6 窗口、菜单、按钮、列表、表格、对话框、滑块、自绘图表和点击音效 |
| Git 协作 | GitHub 仓库 `ThinkingMaoMao/CraftFlow`，13 次语义化提交，两名贡献者均超过 3 次提交 |
| 文档与截图 | `README.md`、设计说明、数据说明、开源核查、构建脚本、测试程序与多页 Word 设计报告 |

## 二、完整业务流程

```mermaid
flowchart LR
    A[客户询盘<br/>CSV / API / 模拟] --> B[AI 可接性分析]
    B --> C[指定立项负责人]
    C --> D{确认立项}
    D -->|建议补充| A
    D -->|成立项目| E[AI 多专家会诊]
    E --> F[供应商匹配]
    F --> G[采购流程负责人决策]
    G --> H[正式报价与成本]
    H --> I[规则 / 朴素贝叶斯风险]
    I --> J[交付节点与责任人]
    J --> K[确认项目完成]
    K --> L[团队月度复盘]
```

业务状态约束是本系统的核心：

- 待确认询盘不能录入报价、登记采购决策或创建交付节点；
- 采购采用/不采用必须指定内部流程负责人；
- 同一订单只能有一条“已中选”报价；
- 任务内部负责人只能来自启用团队成员，供应商、货代、检测机构只能作为外部协作方；
- 项目完成后按钮切换为不可点击的“项目已完成”；
- 月度模拟先清理上一批模拟项目及关联记录，再生成新批次，列表不会无限累积。

## 三、核心功能

### 1. 项目总览

显示出口项目总数、进行中、已完成、待办数量、报价延期风险环和供应商匹配 Top 5。项目列表按阶段优先和目标日期排序，单击切换当前项目，双击已立项项目进入交付；待确认询盘会被明确阻止进入交付。

### 2. 项目立项与客户询盘

展示客户、目的国家、品类、数量、预算、目标交期、定制规格、复杂度、负责人、数据来源和 AI 可接性结论。只有完成 AI 分析并由内部负责人确认的询盘才能转为正式项目。

### 3. AI 行动规划

每个项目可建立多个专家对话，用户可选择财务、采购、选品或合规专家，也可让系统自动选择。协调员汇总专家意见后生成带负责人、期限、状态和来源的行动任务。

### 4. 供应商与采购

左侧维护供应商能力、起订量、交期、历史准时率、响应与资质；右侧搜索选择已立项项目，按匹配分推荐供应商，点击候选后直接查看判断理由、采购预算、正式报价、延期风险和推荐分，并由内部流程负责人决定是否采用报价。

### 5. 交付与追踪

页面内部提供已立项项目搜索和列表，不依赖顶部“当前项目”。可按编号、产品、采购方、国家、状态或负责人查找；点击任意行即可查看完整项目资料、负责人、中选供应商、定制规格和交付节点，并可增删改任务、上移下移、标记完成/未完成和确认项目完成。

### 6. 团队与负责人

管理 1–10 名共享团队成员，显示负责项目数、已完成/总任务、待办和本月活动数。成员详情保留“月度记录”和“项目与任务”两页，不包含季度任务。

### 7. 数据来源与导入

支持客户询盘/项目、供应商和报价 CSV 导入，保留“阿里国际站导入、CRM 导入、CSV 导入、用户授权导出”等来源，并将授权原文件归档到 `data/runtime/imports`。同时支持 HTTPS API + Bearer Token、每 30 秒自动同步和断网模拟询盘。

### 8. 菜单与模型评测

菜单集中提供字体 11–18 px、半透明磨砂强度、点击音效开关、业务规则和模型评测。模型页展示 83 条教学数据上的规则基线与朴素贝叶斯指标、混淆矩阵和解释。

## 四、两人如何完成这次 C++ 大作业

这次作业采用“共同需求分析、分阶段实现、交叉验证”的方式完成。王若枫主要负责总体架构、领域建模、C++ 核心业务规则、Qt 界面、自绘组件、文件持久化、异常机制、测试和发布集成；陈凌霄主要从产品和财务视角参与需求梳理，负责选品与成本规则、采购与交付流程验证、界面体验检查、文档内容核对和最终流程走查。

开发过程中没有把逻辑堆在 `main()`：先确定实体和职责，再建立服务层与仓储层，最后接入 Qt 页面。每完成一个阶段都进行重新编译、核心测试和真实界面走查；发现问题后继续拆分职责或补强业务边界。例如，未立项询盘最初只在界面上禁用，随后把同一条规则下沉到 `CraftFlowService`；模拟数据最初会重复累积，随后增加批次识别和级联清理；项目完成按钮最初可以重复点击，随后改为完成状态锁定并给出提示。

Git 提交历史体现了两人的协作过程：当前仓库共有 13 次提交，其中 `ThinkingMaoMao` 9 次、`TvTort11` 4 次，都满足课程每人至少 3 次提交的要求。提交信息按照 `feat`、`fix`、`refactor`、`build` 分类，可以追踪从初始化、桌面版、专家协作、项目化改造、数据导入、询盘边界到最终界面完善的演进。

## 五、系统架构

```mermaid
flowchart TB
    subgraph UI[表现层 Qt 6 Widgets]
        MW[MainWindow<br/>业务页面与独立查找器]
        EW[ExpertWorkspace]
        TP[TeamPage]
        DI[DataImportPage]
        CP[自绘图表 / 音效 / 菜单]
    end
    subgraph APP[应用与领域层 C++17]
        CF[CraftFlowService]
        SIM[SimulationService]
        EXP[ExpertTeamEngine]
        DImp[DataImportService]
        API[ApiInquiryService]
    end
    subgraph DOMAIN[实体与策略]
        ENT[RfqOrder / Supplier / Quotation / Milestone]
        RISK[RiskPredictor<br/>Rule / Naive Bayes]
        AD[ExpertAdvisor<br/>5 类专家]
        EX[CraftFlowException<br/>4 类异常]
    end
    subgraph INFRA[基础设施]
        REPO[FileRepository<br/>CSV / .tmp / .bak]
        FS[(seed / runtime / imports)]
        NET[Qt Network HTTPS]
    end
    UI --> APP --> DOMAIN --> INFRA
```

核心继承关系：

```text
RiskPredictor
├─ RuleRiskPredictor
└─ NaiveBayesRiskPredictor

ExpertAdvisor
├─ FinanceExpert
├─ ProcurementExpert
├─ ProductSelectionExpert
├─ ComplianceExpert
└─ CoordinatorExpert

CraftFlowException
├─ ValidationException
├─ StorageException
├─ ImportException
└─ ModelException
```

## 六、规则与模型说明

### 1. 供应商匹配规则

匹配分由六部分组成，满分 100：

```text
供应商匹配分 = 品类能力 32 + 数量/MOQ 20 + 历史准时率×25 + 交期 13 + 响应 5 + 资质 5
```

历史准时率只来自“历史完成单数”和“其中准时交付单数”；历史为 0 时使用中性值 0.75，并在界面说明“暂无历史记录”，不会伪造 100% 准时率。

### 2. 报价推荐规则

报价推荐在同项目报价组内先把成本、交期归一化，再与供应商分和风险得分加权：

```text
报价推荐分 = 0.42×供应商分 + 0.28×风险得分 + 0.16×成本得分 + 0.14×交期得分
```

### 3. 风险模型

风险特征为交期缺口、定制复杂度、历史准时率和数量/MOQ 比例。系统同时提供透明规则基线与带拉普拉斯平滑的朴素贝叶斯分类器；评测固定随机种子，按 80% 训练、20% 测试计算准确率、精确率、召回率和 F1。输出包括延期概率、风险等级、原因和建议，只辅助决策，不自动修改项目状态。

### 4. AI 专家规则

财务专家关注预算、成本和现金流；采购专家关注 MOQ、交期与供应商履约；选品专家关注品类、材质和定制规格；合规专家关注版权、商标、CE/RoHS/EN71；协调员汇总意见并给出行动顺序。专家引擎参考 Microsoft Prompt Flow（MIT）公开的“角色流程拆分、模板与运行结果分离”思想，但本项目没有复制其代码或安装其运行库。

## 七、数据持久化与异常处理

系统持久化 10 类业务 CSV：`orders`、`suppliers`、`quotes`、`milestones`、`team_members`、`expert_sessions`、`expert_messages`、`procurement_decisions`、`team_activities`、`risk_training`。

保存流程为：领域对象校验 → CSV 编码 → 写入 `.tmp` → `flush` → 旧文件改名 `.bak` → 临时文件替换正式文件。失败时清理临时文件并尝试从 `.bak` 恢复。启动时检查重复编号、跨文件引用、团队人数、日期、币种和值域。

异常分为四类：

- `ValidationException`：空字段、负数、非法日期、未立项报价/任务等业务错误；
- `StorageException`：文件打开、写入、替换或恢复失败；
- `ImportException`：CSV 列数、类型、日期、引用或值域错误；
- `ModelException`：训练数据不足、类别缺失、模型未训练或特征越界。

界面边界统一捕获异常并显示中文原因，不让异常终止程序。

## 八、编译、运行与测试

### 环境要求

- Windows 10/11 x64；
- Visual Studio 2022，安装“使用 C++ 的桌面开发”；
- CMake 3.21 或更高版本；
- Qt 6.8.3 MSVC 2022 64-bit。

### 直接运行

双击发布包：

```text
dist\CraftFlow\CraftFlow.exe
```

发布目录已包含 Qt 与 MSVC 运行库，不需要单独安装 Qt。

### 从源码编译

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

默认 Qt 路径为 `C:\Qt\6.8.3\msvc2022_64`。如路径不同：

```powershell
.\scripts\build.ps1 -QtPrefix "D:\Qt\6.8.3\msvc2022_64"
```

编译输出：

```text
build\cmake-release\bin\Release\CraftFlow.exe
```

### 运行测试与生成发布包

```powershell
.\scripts\test.ps1
.\scripts\package.ps1
```

核心测试正常输出 `All CraftFlow core tests passed.`；界面走查覆盖全部页面、主要弹窗、音效、未立项拦截、项目选择、大字号、项目完成状态、模拟替换和团队活动。

## 九、操作步骤

1. 启动程序，使用默认账号 `C++`、密码 `C++` 登录，或注册最多 8 个字符的新账号；本机最多 10 个账号。
2. 在“项目立项”选择待确认询盘，选择立项负责人，点击“AI 分析是否可接”，结论为“建议接”后确认立项。
3. 在“AI 行动规划”创建项目对话，选择专家或自动分析，并可生成带负责人和期限的任务。
4. 在“供应商与采购”搜索项目、查看供应商匹配、选择候选供应商，录入正式报价并由内部流程负责人决定是否采用。
5. 在“交付与追踪”搜索或点击已立项项目，编辑项目、维护交付节点、标记完成/未完成并确认项目完成。
6. 在“团队与负责人”管理成员，查看负责项目和月度工作记录。
7. 在“数据来源与导入”导入获授权 CSV、配置 HTTPS API 或生成模拟询盘。
8. 在“菜单”调整字体、磨砂强度和音效，查看规则与运行模型评测。
9. 在“文件”菜单检查数据完整性或打开数据目录。

## 十、数据与安全边界

- `data/seed` 与月度模拟均为课程构造数据，不代表真实企业、客户或平台交易；
- 导入数据必须来自本人或团队获授权的导出文件；
- 系统不爬取平台后台，不保存阿里国际站或 CRM 登录密码、Cookie；
- API 授权码只在请求时使用，不写入业务 CSV 或 Git；
- CraftFlow 本地团队账号保存加盐 SHA-256 散列值而非明文；生产系统应升级为 Argon2id/bcrypt 随机盐；
- 真实业务数据不提交公开仓库，导入原文件保存在本机 `runtime/imports`。

## 十一、技术亮点

1. **业务规则下沉**：未立项限制既在界面禁用，也在业务层抛异常，无法绕过 UI 写入非法数据。
2. **两套策略模式**：风险预测与专家会诊都通过抽象接口动态分派，新增算法只需增加子类。
3. **可靠文件持久化**：版本头、CSV 转义、`.tmp`、`.bak`、恢复和跨文件校验共同保护数据。
4. **可解释决策**：供应商匹配、报价推荐、风险预测和专家结论均显示依据或公式。
5. **数据生命周期管理**：模拟数据自动替换旧批次，真实导入保留来源，种子数据只复制不覆盖。
6. **完整 GUI 工程化**：独立项目查找器、搜索按钮、字重与字号调整、磨砂滑块、自绘图表、点击音效和大字号适配。
7. **安全资源选择**：只参考许可证明确的开源设计思想，不复制来源不明代码、不运行下载脚本或二进制。

## 十二、目录结构

```text
CraftFlow/
├─ CMakeLists.txt
├─ README.md
├─ data/
│  ├─ seed/
│  └─ runtime/
├─ docs/
├─ resources/
├─ scripts/
├─ src/
│  ├─ core/
│  ├─ infra/
│  └─ ui/
├─ tests/
└─ dist/CraftFlow/
```

## 十三、已知限制与演进方向

当前版本是单机课程桌面系统：团队账号是本地共享账号，CSV 适合小规模数据，AI 专家是离线可解释规则与教学模型，演示汇率固定。真实商业系统应接入服务端数据库、官方授权 API、消息队列、RBAC/SSO、操作审计、慢散列密码、模型漂移监控和人工审批流程。

## 参考来源

1. Qt 官方文档：<https://doc.qt.io/qt-6/>
2. Microsoft Prompt Flow（MIT）：<https://github.com/microsoft/promptflow>
3. Prompt Flow MIT License：<https://github.com/microsoft/promptflow/blob/main/LICENSE>
4. C++ `std::filesystem` / 文件流标准说明：<https://en.cppreference.com/w/cpp>
5. 朴素贝叶斯分类与拉普拉斯平滑通用教材方法，具体实现与特征离散化均为本项目原创。
6. 项目 GitHub 仓库：<https://github.com/ThinkingMaoMao/CraftFlow>
