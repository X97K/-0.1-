<title>My_Awaking_Game · 项目说明 README</title>

# My_Awaking_Game

基于 Unreal Engine 5.3 的都市异能 / 玄幻修仙单机原型：从觉醒天赋开始，打大考、进学府、接学府任务。

> 当前为单机垂直切片（Vertical Slice），**不包含联机功能**。长期目标是开放世界多人在线，架构已为联机预留改造点。

---

## 简介

本项目改编自「都市异能 + 玄幻修仙」小说世界观（目前采用的是我自己的小说大纲），项目是跑通这类小说开篇的完整体验链：**觉醒天赋 → 体验战斗 → 正式觉醒 → 大考 → 选择学府 → 学府任务**。

- 单机可玩原型，每个玩法阶段可独立演示、独立拆除
- C++ 负责数据与规则（子系统 + 数据表），蓝图负责表现与编排
- 战斗基于 GAS（Gameplay Ability System）
- 存档采用本地单槽 `AutoSave`

---

## 核心玩法循环

![核心玩法循环](https://feishu.cn/file/CIp6bJ96pox16TxXcNrc3wfonPq)

- 蓝色：体验与觉醒
- 橙色：大考与录取
- 绿色：学府任务
- 灰色：中性节点（启动 / 登录 / 存档）

**流程图源码（Mermaid，修改后重新导出图片）**

```mermaid
flowchart TD
    S([启动游戏]) --> L[LoginScreenMap
注册 / 登录]
    L --> A[AwakingMap
体验觉醒]
    A --> B[体验战斗
击败 Boss]
    B --> C[OfficialAwakeningMap
正式觉醒 · 选天赋 / 职业]
    C --> D[Arena_Map
大考]
    D --> E{成绩档位判定}
    E -->|录取| F[AcademyMap
学府]
    E -->|落榜| G[ThumbMap
落榜提示]
    F --> H[Exam_Map
学府开学检测]
    F --> I[CollectQuestMap
限时收集任务]
    H --> J[结算 / 奖励
龙币 · 学院积分 · 经验]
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

| 场景 | 图片 |
|-|-|
| 体验觉醒、体验战斗界面 | 视频1，截止到23秒，23秒到30秒结束为体验阶段  <br/>视频2，为体验觉醒->体验战斗不包含重新觉醒的演示  <br/>视频3，为体验觉醒->体验战斗包含重新觉醒的演示  <br/>视频x:为另外一条成长线路，为无天赋觉醒，因为时间关系所以没有完整完成该类角色的成长系统 |
| 大考战斗 | 视频4：包含正式觉醒->大考阶段的演示（包含角色受到斩杀线也就是死亡自动弹出结果页面）  <br/>视频5：包含正式觉醒->大考阶段的演示（不包含角色受到斩杀线也就是死亡自动弹出结果页面，而是由玩家选择提前结束大考进行选择学府） |
| 学府管家 | 视频6：展示学府检测任务，需要先到学府管家中接取任务，否则到学府检测那里是无法切换到相应关卡的；学府检测的战斗展示以及一个收集任务的展示 |
| 完整演示 | 视频7：包含一些技能描述以及修改了之前视频伤害以及四维属性的数值调整为整数 |

<blockquote><p>视频1：</p><figure view-type="Preview"><source name="QQ20261130-102755-HD.mp4" mime="video/mp4" origin-height="1022.000000" origin-width="1910.000000" size="29366398" token="Fzojbb2sfoFF2VxLm3ocN6qin2d"/></figure></blockquote>

视频2：

<figure view-type="Preview"><source name="QQ20261130-103150-HD.mp4" mime="video/mp4" origin-height="1030.000000" origin-width="1910.000000" size="98373778" token="G9ePb6K6VoPkGNxjqpAcgI0anPd"/></figure>

视频3：

<figure view-type="Card"><source name="QQ20261130-110931-HD.mp4" mime="video/mp4" size="143668590" token="GkqobHAJloytkcx7uh6ctVobnHf"/></figure>

视频x:

<figure view-type="Preview"><source name="QQ20261130-110827-HD.mp4" mime="video/mp4" origin-height="1028.000000" origin-width="1916.000000" size="16187504" token="C7EbbbngWogLL5xsxLYcl8jwn4g"/></figure>

视频4：

<figure view-type="Card"><source name="QQ20261130-111634-HD.mp4" mime="video/mp4" size="332630164" token="T7B9bkRQboN9BcxMnMucaBWsnvc"/></figure>

视频5：

<figure view-type="Card"><source name="QQ20261130-112510-HD.mp4" mime="video/mp4" size="149327312" token="VDuWbkOTQoYogXx1Mihcw9qGn4d"/></figure>

视频6：

<figure view-type="Card"><source name="QQ20261130-113338-HD.mp4" mime="video/mp4" size="527349134" token="XemebW5DwoL2sbxm8yGch2mNnme"/></figure>

视频7：

<figure view-type="Card"><source name="QQ20261201-101855-HD.mp4" mime="video/mp4" size="1196018095" token="UuczbP0afoCeE4xksLjcA6ZjnYf"/></figure>



---

## 环境要求

| 项 | 要求 |
|-|-|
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

> 仓库只包含代码、蓝图、数据表、地图与文档；第三方素材（`Brushify`、`Frank_RPG_*` 等）未入库，需要从 Fab / 商店重新下载后放回 `Content/`。本地项目也可直接拷贝整个目录，不需要 Git。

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
|-|-|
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
|-|-|
| `W / A / S / D` | 移动 |
| 鼠标 | 视角 |
| `Space` | 跳跃 |
| 鼠标左键 / 普攻键 | 普通攻击 |
| 技能键 | 技能 1 / 技能 2 / 大招（以 IMC 为准，待核对） |
| `I` | 打开 / 关闭学府管家 |
| `Z` | 查看大考 / 测验结果（预览，不发奖） |
| m | 暂停 / 设置 |
| c | 半蹲 |
| 左shift | 加速 |
| 数字键1 | 通用技能，属于职业相关的技能 |
| 数字键2 | 第二技能，与自身觉醒的天赋相关的技能 |
| 数字键4 | 大招技能，项目中仅限于体验战斗阶段使用，项目中后设置成到达天耀级可以显示 |
| o | 背包纳戒，显示金钱 |
| b | 显示天赋、职业、称号、等级、经验、属性 |



> 待补：技能键位请从 `Content/BP_Player/增强输入/基础`（IMC）核对后填写。

---

## 系统架构速览

| 子系统 | 职责 |
|-|-|
| `UMyAwakingGameInstance` | 流程阶段、最终属性、天赋 / 职业选择、觉醒重置 |
| `UMyArenaSubsystem` | 考核计数、用时、结算、成绩记录 |
| `UMyQuestSubsystem` | 任务接取、进度、限时、交付 / 回收（收集任务） |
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
    BP["蓝图
编排 / 表现"] -->|调用接口| SUB["GameInstance 子系统
（唯一数据入口）"]
    SUB -->|广播委托| UI["UMG 控件
（只负责显示）"]
    SUB -->|读配置| DT[("DataTable / DataAsset")]
    SUB -->|打包 / 恢复| SAVE["MySaveSubsystem
AutoSave.sav"]
```

> 详细架构、命名规范、编码约定与联机预留点，见《协作规范 AGENTS》与《工程规范 AGENTS 专业版》。

---

## 配置参考（觉醒 / 天赋 / 职业）

`UMyAwakingGameInstance`：

图1：确定觉醒前的基础属性

![](https://feishu.cn/file/YwV7bLlSUozPvtx2eGzcy5sanVd)

图2：天赋的基础设置（后面我正在做一个C++版的觉醒系统）

![](https://feishu.cn/file/SkUSbEwDVopuWcxc0CLcubkBnzf)

![](https://feishu.cn/file/X6xqb0k01orn7gxopgQcxJIhnke)

图3：职业的基础设置

![](https://feishu.cn/file/XfS8b9Cp7oGqf0xpsDGcqY30npd)

![](https://feishu.cn/file/V19ZbCvf0oJ0GMxIvhacNFZqnab)

图4：天赋重置

![](https://feishu.cn/file/MbqNbabWnoHc9cxDvnacTaevncb)

![](https://feishu.cn/file/UKcWbsGCmoNjovxUX4gc0gyknGh)

## 战斗与 AI 概览

### 玩家 GAS 技能系统

| 层 | 内容 |
|-|-|
| 属性 | `PlayerAbilitySystemAttributeSet`：生命 / 法力 / 攻击 / 防御 / 攻速，带上下限夹取 |
| 技能基类 | `MyGameplayAbility`：统一「激活 → 扣蓝 → 冷却 → 播蒙太奇 → 结算 → 结束」流程 |
| 技能族 | 普攻 `MyBasicAttackAbility`、职业通用 `MySharedAttackAbility`、天赋 `MyTalentAbilities`（6 元素）、大招 `MyUltimateAbility` |
| 输入槽 | `Input.Attack` / `Input.Skill.Shared` / `Input.Skill.Talent` / `Input.Skill.Ultimate` |
| 授予 | `GiveAbilityWithInputTag`；天赋 / 职业从 GameInstance 读取；大招默认 3 境 1 阶解锁，体验阶段豁免 |
| 伤害 | `GE_Damage` + `ExecCalc_Damage`：攻击 × 倍率 × 防御减伤 + 固定伤害，最终四舍五入取整 |
| 效果族 | `GE_Cooldown`、`GE_Buff`、`GE_DebuffRoot`、`GE_DebuffAttackSpeed`、`GE_DamageOverTime`、`GE_BuffIgnoreDefense` 等 |
| 配置 | `DT_TalentAbility`（天赋 → 技能类）、技能数值总览文档 |

`MyTalentAbilities`：天赋技能

![](https://feishu.cn/file/K73xbBFwuotnsqxPiTPcUrUjnfg)

![](https://feishu.cn/file/Qr6Sb0kgeok1VExOK2pc61oZn6c)

`MySharedAttackAbility`**：**通用职业技能，之所以只标注了战士，是因为两者伤害一样，只是攻击范围不一样，所以在蓝图里编辑即可

![](https://feishu.cn/file/Bn0Fb8pb0oG6okxrMiXcekWpnPc)



![](https://feishu.cn/file/KlIUbUHFkoDYGwx6MMvc7O4Bn3b)

![](https://feishu.cn/file/XljtbTGERoUHVPxxxb9cKZnAnv7)

![](https://feishu.cn/file/HCNbblo2goCu7Kx8BpXcJKJnnOf)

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
|-|-|-|
| 编辑器启动图 | `Config/DefaultEngine.ini` → `EditorStartupMap` | `LoginScreenMap` |
| 游戏默认图 | `Config/DefaultEngine.ini` → `GameDefaultMap` | `AwakingMap` |
| 打包地图列表 | `Config/DefaultGame.ini` | 待补：确认已列出的地图 |
| 存档路径 | `Saved/SaveGames/AutoSave.sav` | 单槽存档，勿新建槽名 |

**启用插件**

- `GameplayAbilities`
- `EnhancedInput`（模块依赖）
- `PythonScriptPlugin`：编辑器 Python 自动化，仅用于排障 / 批量导出资产信息，不参与游戏运行
- `TAPython`：编辑器 Python 工具面板（QueryTools / ShelfTools），仅编辑器使用，项目无自定义工具
- `ModelingToolsEditorMode`（仅编辑器）

---

## 打包（待补充）

> 当前仓库无 Build 目录，尚未提供打包产物。打包完成后补充 RunUAT BuildCookRun 命令与输出目录说明。

---

## 联系方式

- 作者：待补
- 邮箱：待补
- 仓库：待补