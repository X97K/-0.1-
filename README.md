# My_Awaking_Game

基于 Unreal Engine 5.3 的都市异能 / 玄幻修仙单机原型：从觉醒天赋开始，打大考、进学府、接学府任务。

![Engine](https://img.shields.io/badge/Unreal%20Engine-5.3-0E1128)
![Language](https://img.shields.io/badge/C%2B%2B17%20%2B%20Blueprint-00599C)
![Status](https://img.shields.io/badge/status-prototype-orange)
![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11-0078D4)

> 当前为单机垂直切片（Vertical Slice），**不包含联机功能**。长期目标是开放世界多人在线，架构已为联机预留改造点。

---

## 简介

本项目改编自「都市异能 + 玄幻修仙」小说世界观，目标是跑通小说开篇的完整体验链：**觉醒天赋 → 体验战斗 → 正式觉醒 → 大考 → 选择学府 → 学府任务**。

- 单机可玩原型，每个玩法阶段可独立演示、独立拆除
- C++ 负责数据与规则（子系统 + 数据表），蓝图负责表现与编排
- 战斗基于 GAS（Gameplay Ability System）
- 存档采用本地单槽 `AutoSave`

---

## 核心玩法循环

<img src="docs/images/loop.jpg" alt="核心玩法循环" width="720">

- 蓝色：体验与觉醒
- 橙色：大考与录取
- 绿色：学府任务
- 灰色：中性节点（启动 / 登录 / 存档）

<details>
<summary>流程图源码（Mermaid，修改后重新导出图片）</summary>

```mermaid
flowchart TD
    S([启动游戏]) --> L[LoginScreenMap<br/>注册 / 登录]
    L --> A[AwakingMap<br/>体验觉醒]
    A --> B[体验战斗<br/>击败 Boss]
    B --> C[OfficialAwakeningMap<br/>正式觉醒 · 选天赋 / 职业]
    C --> D[Arena_Map<br/>大考]
    D --> E{成绩档位判定}
    E -->|录取| F[AcademyMap<br/>学府]
    E -->|落榜| G[ThumbMap<br/>落榜提示]
    F --> H[Exam_Map<br/>学府开学检测]
    F --> I[CollectQuestMap<br/>限时收集任务]
    H --> J[结算 / 奖励<br/>龙币 · 学院积分 · 经验]
    I --> J
    J -->|返回学府| F
    J -. 存档 .-> K[(AutoSave.sav)]

    classDef s1 fill:#E8F0FF,stroke:#3370FF,stroke-width:2px,color:#1F2329
    classDef s2 fill:#FFF1E0,stroke:#FF7A00,stroke-width:2px,color:#1F2329
    classDef s3 fill:#E6F8E8,stroke:#00A63E,stroke-width:2px,color:#1F2329
    classDef neutral fill:#F5F6F7,stroke:#8F959E,color:#1F2329
    class A,B,C s1
    class D,E,G s2
    class F,H,I,J s3
    class S,L,K neutral
```

</details>

---

## 功能特性

### 已实现

- **觉醒与职业**：天赋抽取、职业选择、体验 / 正式两段觉醒
- **GAS 战斗**：属性、普攻、技能、大招、Boss 多阶段 AI、伤害结算
- **大考**：击杀计数、用时统计、档位判定、学府录取
- **学府**：管家界面、学院积分、每月补贴、学府测验
- **任务**：限时收集、进度追踪、交付 / 超时 / 回收、结果面板
- **成长与背包**：等级经验、称号、25 格背包、龙币
- **存档读档**：阶段、属性、等级、称号、背包、任务、成绩、位置

### 进行中

- 登录界面入口接线（`LoginScreenMap` 已建，尚未接入流程）
- 成长系统扩展（四维 / 属性成长）

### 未实现

- 联机 / 多人
- 开放世界与大地图

---

## 截图 / 演示

<!-- 待补：建议放 3 张，命名后放进 docs/images/ -->

| 场景 | 图片 |
|---|---|
| 觉醒界面 | `<!-- docs/images/01-awakening.png -->` |
| 大考战斗 | `<!-- docs/images/02-arena.png -->` |
| 学府管家 | `<!-- docs/images/03-academy.png -->` |

<!-- 待补：如有演示视频，在此添加链接 -->

---

## 环境要求

| 项 | 要求 |
|---|---|
| 引擎 | Unreal Engine **5.3**（版本必须一致，5.4+ 打开会提示升级） |
| IDE | Visual Studio **2022**（安装「使用 C++ 的游戏开发」工作负载） |
| 系统 | Windows 10 / 11 64 位 |
| 磁盘 | 建议预留 50 GB 以上（引擎 + 素材包） |
| 版本管理 | Git（GitHub 私有仓库：https://github.com/X97K/-0.1-） |

---

## 快速开始

### 1. 获取代码

```bash
git clone https://github.com/X97K/-0.1-.git
cd -0.1-
```

> 仓库只包含代码、蓝图、数据表、地图与文档；第三方素材（`Brushify`、`Frank_RPG_*` 等）未入库，需要从 Fab / 商店重新下载后放回 `Content/`。
> 本地项目也可直接拷贝整个目录，不需要 Git。

### 2. 生成工程文件

右键 `My_Awaking_Game.uproject` → **Generate Visual Studio project files**

### 3. 编译

PowerShell（引擎路径按本机实际安装位置调整）：

```powershell
& "C:\Program Files\Epic Games\UE_5.3\Engine\Build\BatchFiles\Build.bat" `
  My_Awaking_GameEditor Win64 Development `
  -Project="C:\UE_Projects\My_Awaking_Game\My_Awaking_Game.uproject" -WaitMutex
```

也可以在 Visual Studio 中打开 `My_Awaking_Game.sln`，选择 `Development Editor | Win64` 编译。

### 4. 打开项目

双击 `My_Awaking_Game.uproject`。首次打开会编译 Shader，需要等待几分钟。

---

## 试玩路线

| 项 | 说明 |
|---|---|
| 编辑器启动图 | `LoginScreenMap` |
| 游戏默认图 | `AwakingMap` |
| 登录流程 | 尚未接线，可直接从 `AwakingMap` 开始 |

最短验证路径：

```
AwakingMap（觉醒 / 体验）
  → OfficialAwakeningMap（正式觉醒）
  → Arena_Map（大考）
  → AcademyMap（学府）
  → Exam_Map（开学检测）/ CollectQuestMap（收集任务）
```

---

## 操作说明

| 按键 | 功能 |
|---|---|
| `W / A / S / D` | 移动 |
| 鼠标 | 视角 |
| `Space` | 跳跃 |
| 鼠标左键 / 普攻键 | 普通攻击 |
| 技能键 | 技能 1 / 技能 2 / 大招（以 IMC 为准，待核对） |
| `I` | 打开 / 关闭学府管家 |
| `Z` | 查看大考 / 测验结果（预览，不发奖） |
| `Esc` | 暂停 / 设置 |

<!-- 待补：技能键位请从 Content/BP_Player/增强输入/基础（IMC）核对后填写 -->

---

## 系统架构速览

| 子系统 | 职责 |
|---|---|
| `UMyAwakingGameInstance` | 流程阶段、最终属性、天赋 / 职业选择、重觉醒重置 |
| `UMyArenaSubsystem` | 考核计数、用时、结算、成绩记录 |
| `UMyQuestSubsystem` | 任务接取、进度、限时、交付 / 回收 |
| `UMyInventorySubsystem` | 25 格背包、龙币、月补月份 |
| `UMyProgressionSubsystem` | 等级经验、称号、学院积分 |
| `UMySaveSubsystem` | 存档打包 / 写盘 / 读档 |

流程阶段：

```
Register → Experience → FormalAwakening → QuestRunning → Academy → Arena
```

数据流（C++ 与蓝图的分工）：

```mermaid
flowchart LR
    BP["蓝图<br/>编排 / 表现"] -->|调用接口| SUB["GameInstance 子系统<br/>（唯一数据入口）"]
    SUB -->|广播委托| UI["UMG 控件<br/>（只负责显示）"]
    SUB -->|读配置| DT[("DataTable / DataAsset")]
    SUB -->|打包 / 恢复| SAVE["MySaveSubsystem<br/>AutoSave.sav"]
```

> 详细架构、命名规范、编码约定与联机预留点，见 [AGENTS.md](AGENTS.md) 与 [AGENTS专业版.md](AGENTS专业版.md)。

---

## 战斗与 AI 概览

### 玩家 GAS 技能系统

| 层 | 内容 |
|---|---|
| 属性 | `PlayerAbilitySystemAttributeSet`：生命 / 法力 / 攻击 / 防御 / 攻速，带上下限夹取 |
| 技能基类 | `MyGameplayAbility`：统一「激活 → 扣蓝 → 冷却 → 播蒙太奇 → 结算 → 结束」流程 |
| 技能族 | 普攻 `MyBasicAttackAbility`、职业通用 `MySharedAttackAbility`、天赋 `MyTalentAbilities`（6 元素）、大招 `MyUltimateAbility` |
| 输入槽 | `Input.Attack` / `Input.Skill.Shared` / `Input.Skill.Talent` / `Input.Skill.Ultimate` |
| 授予 | `GiveAbilityWithInputTag`；天赋 / 职业从 GameInstance 读取；大招默认 3 境 1 阶解锁，体验阶段豁免 |
| 伤害 | `GE_Damage` + `ExecCalc_Damage`：攻击 × 倍率 × 防御减伤 + 固定伤害，最终四舍五入取整 |
| 效果族 | `GE_Cooldown`、`GE_Buff`、`GE_DebuffRoot`、`GE_DebuffAttackSpeed`、`GE_DamageOverTime`、`GE_BuffIgnoreDefense` 等 |
| 配置 | `DT_TalentAbility`（天赋 → 技能类）、[技能数值总览](docs/技能数值总览.md) |

技能互斥靠 `State.Ability.Activating` 标签：技能运行期间不能再次激活，这一条在基类统一处理，不用每个技能单独配。

### 怪物与 Boss AI

**怪物（`AMyMonsterCharacter` + `BT_Monster`）**

- `BP_Monster` 是母版，`BP_Monster_A/B`、`BP_Monster_ExamA/B` 只改 Mesh 和三项数值
- 行为树：巡逻 → 发现玩家 → 追击 → 近战
- 黑板键：`TargetActor`、`bIsDead`、`DistanceToTarget`、`bInChaseRange`
- C++ 每 0.5 秒把 0 号玩家写进 `TargetActor`
- 死亡 → `HandleDeath` → 自动 `ReportKill(1)`
- 依赖 NavMesh；`MoveTo` 的 `AcceptableRadius` 必须小于攻击距离

**Boss（`AMyBossCharacter` + `BT_Boss`）**

- 固定炮台型：站在远处按阶段放招
- 行为树：`BTService_BossPhase` 每 0.25 秒刷新目标 / 距离 / 阶段 / 是否在射程；`BTTask_BossCastSkill` 放招；`BTTask_BossMelee` 近战
- 阶段血线：默认 1500 / 800（`BP_Boss` Class Defaults 可改）
- 招式表 `PhaseAbilitySlots`：一阶段加速死亡气息、二阶段死亡沼泽、三阶段死亡凝视；加招式 = 数组加一项
- 狂暴：半血触发 `GE_BossEnrage`（攻速 ×2 + `State.Boss.Enraged`）
- 死亡气息：挂 180 秒，只作用于 0 号玩家（`TargetPlayerIndex`）

---

## 目录结构

```
My_Awaking_Game/
├── Config/                 # 引擎与项目配置
├── Content/
│   ├── Data/               # 数据表与数据资产（天赋、职业、任务、档位、称号）
│   ├── GAS/                # 天赋技能映射表
│   ├── BP/                 # 交互类蓝图（传送门、触发器等）
│   ├── BP_Player/          # 玩家蓝图与技能蓝图
│   ├── BP_Enemy/           # 怪物与 AI 蓝图
│   ├── BP_Boss/            # Boss 与技能蓝图
│   ├── UMG/                # 界面控件（HUD、任务、设置、技能栏）
│   └── Map/                # 关卡（含 CombatLevel 战斗图）
├── Source/My_Awaking_Game/ # C++ 模块
├── docs/                   # 设计与接线文档
├── AGENTS.md               # 项目规范（白话版）
├── AGENTS专业版.md          # 项目规范（工程术语版）
└── My_Awaking_Game.uproject
```

---

## 配置说明

| 配置 | 位置 | 说明 |
|---|---|---|
| 编辑器启动图 | `Config/DefaultEngine.ini` → `EditorStartupMap` | `LoginScreenMap` |
| 游戏默认图 | `Config/DefaultEngine.ini` → `GameDefaultMap` | `AwakingMap` |
| 打包地图列表 | `Config/DefaultGame.ini` | <!-- 待补：确认已列出的地图 --> |
| 存档路径 | `Saved/SaveGames/AutoSave.sav` | 单槽存档，勿新建槽名 |

**启用插件**

- `GameplayAbilities`：GAS（属性、技能、GameplayEffect）
- `EnhancedInput`（模块依赖）：输入动作与映射
- `PythonScriptPlugin`：编辑器 Python 自动化，仅用于排障 / 批量导出资产信息，不参与游戏运行
- `TAPython`：编辑器 Python 工具面板（QueryTools / ShelfTools），仅编辑器使用，项目无自定义工具
- `ModelingToolsEditorMode`：编辑器建模（仅编辑器）

---

## 打包（待补充）

<!-- 待补：当前仓库无 Build 目录，尚未提供打包产物。打包完成后补充以下内容： -->
<!--
```bash
RunUAT.bat BuildCookRun -project="C:/UE_Projects/My_Awaking_Game/My_Awaking_Game.uproject" ^
  -noP4 -platform=Win64 -clientconfig=Shipping -cook -allmaps -build -stage -pak -archive ^
  -archivedirectory="C:/Builds/MyAwakingGame"
```
-->

---

## 调试与验证

控制台命令（`AMyPlayerBase` 的 Exec）：

| 命令 | 作用 |
|---|---|
| `DebugAddGold 5000` | 增加龙币，背包实时刷新 |
| `DebugAddPoints 100` | 增加学院积分，学府管家实时刷新 |
| `KillAllEnemies` | 清场，用于快速验证结算 |

日志标签：`[金钱]`、`[学院积分]`、`[月补]`、`[存档]`、`[任务]`、`[拾取]`、`[考核]`、`[大招]`、`[状态]`

> 完整验证清单见 [AGENTS专业版.md](AGENTS专业版.md) 第 14 节。

---

## 常见问题

### 1. 双击 `.uproject` 提示模块缺失或版本不匹配？

先右键 `.uproject` 重新生成 Visual Studio 工程文件，再编译 `My_Awaking_GameEditor`。

### 2. 编译提示找不到 UE 5.3？

把 `Build.bat` 的路径改成你本机实际安装位置。

### 3. 打开蓝图报「无访问」？

通常是控件变量未赋值或数组访问越界，检查 `Construct` 里的赋值顺序和数组长度判断。

### 4. 按 I / Z 没反应，或角色不能移动？

输入模式被 `SetInputMode_UIOnlyEx` 卡住，检查对应面板关闭时是否恢复 `GameAndUI + 鼠标`。

### 5. 存档在哪里？旧档能用吗？

存档在 `Saved/SaveGames/AutoSave.sav`。`AwakingSave.sav` 是早期废弃槽，不要使用。

### 6. 为什么没有登录流程？

`LoginScreenMap` 与注册界面已存在，但入口尚未接线，属于已知限制。

### 7. 点了「重新觉醒」，回到 AwakingMap 还是旧天赋 / 旧属性？

说明重置没清到 C++ 字段。`BP_MyGameInstance.ResetAwakenProgress` 里要先调父类的 `ResetAwakenData`（清最终属性、天赋 / 职业技能类、读档残留），再清蓝图的 `AwakenState` / `SelectedTalent` / `SelectedClass`，并且必须在 `OpenLevel` 之前调用。

---

## 已知限制与路线图

**已知限制**

- 单机原型，无联机 / 多人
- 登录入口尚未接线
- 部分地图与美术资源为占位
- 旧存档缺少新字段时按默认值处理

**路线图**

1. 登录流程接线
2. 成长系统扩展（属性 / 四维）
3. 更多学府任务与关卡内容
4. 联机改造（见 AGENTS 第 12 节预留点）

---

## 贡献指南

个人项目，约定从简：

1. 改代码前先读 [AGENTS.md](AGENTS.md)
2. 分支命名：`feature/xxx`、`fix/xxx`
3. 提交信息：`feat: ...`、`fix: ...`、`docs: ...`
4. 提交前确认 C++ 编译通过，蓝图无编译错误
5. 提交并推送：`git add -A` → `git commit -m "类型: 说明"` → `git push`

---

## 第三方素材与致谢

本项目使用以下商店 / Fab 资源包（版权归原作者，仅用于学习与演示）：

- `Frank_RPG_Fighter` / `Frank_RPG_Mage`
- `MonsterFullPackVol1`
- `Spiders_pack`
- `Tropical_Forest`
- `Brushify`
- `LevelPrototyping`
- `ThirdPerson`
- `SkillIcons`
- `Population_System`

<!-- 待补：补充每个资源包的作者与许可链接 -->

---

## 许可证

<!-- 待补：当前仓库尚未添加 LICENSE 文件。确定许可方式（私有 / MIT / 其他）后，在此写明并添加 LICENSE 文件。 -->

---

## 联系方式

- 作者：<!-- 待补 -->
- 邮箱：<!-- 待补 -->
- 仓库：<!-- 待补 -->
