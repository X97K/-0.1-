# AGENTS.md

> 本文件是给 AI 协作者（以及未来的自己）看的项目说明书。
> **动手改任何东西之前，先读完第 3、4、5、10、15 节。** 这个项目是「C++ 骨架 + 蓝图表现」的混合结构，改了错误的一层会比不改更麻烦。
>
> **沟通约定**
> - 解释用白话，先讲「为什么」再给「怎么做」，不堆术语
> - 蓝图改动要细到引脚级（哪个节点、哪根线、接到哪个针），并说明改完怎么验证
> - 先给方案再动手；涉及多处改动时拆成可独立验证的小步
> - 新系统按「子系统 + 数据表 + UI」三段拆，方便以后插入或整段拔掉
> - 大改前留备份；不覆盖用户已有的资产命名

---

## 1. Project Overview（项目基础信息）

**项目类型**
- 基于「都市异能 + 玄幻修仙」两类小说世界观衍生的游戏项目
- 当前是单机可玩原型，长期目标是**开放世界多人在线**（现阶段不做联机，但代码结构要为以后留口子）

**项目用途**
- 跑通小说开篇的核心体验链：
  **觉醒天赋 → 大考 → 选择学府 → 学府任务（开学检测 / 收集任务）**
- 每个环节都要能独立演示、独立拆掉重做，所以系统之间靠子系统 + 数据表解耦，不写死互相调用

**引擎与工具**
- Unreal Engine **5.3**
- Visual Studio **2022**（C++ 编译）
- 语言：C++17 + 蓝图 + UMG
- 版本管理：Git（GitHub 私有仓库：https://github.com/X97K/-0.1-）

**项目技术线包含的插件**（见 `My_Awaking_Game.uproject`）
| 插件 | 用途 |
|---|---|
| `GameplayAbilities` | GAS：属性、技能、GameplayEffect |
| `EnhancedInput`（模块依赖，默认启用） | 输入动作 `IA_*` / 输入映射 |
| `PythonScriptPlugin` | 编辑器 Python 自动化；仅用于排障 / 批量导出资产信息，不参与游戏运行 |
| `TAPython` | 编辑器 Python 工具面板（QueryTools / ShelfTools）；仅编辑器使用，项目无自定义工具 |
| `ModelingToolsEditorMode` | 编辑器建模（仅 Editor） |

**C++ 模块**
- 模块名：`My_Awaking_Game`（Runtime）
- 依赖：`Core`、`CoreUObject`、`Engine`、`InputCore`、`EnhancedInput`、`GameplayAbilities`、`GameplayTags`、`GameplayTasks`、`AIModule`
- UE5 里行为树在 `AIModule`，不要再去找 `BehaviorTree` 模块

**当前已实现范围**
- 注册（`W_Register`，登录图入口未接线）
- 体验觉醒 → 选职业 → 打 Boss → 正式觉醒
- 大考（`Arena_Map`）→ 成绩档位 → 录取学府
- 学府（`AcademyMap`）：管家界面、学院积分、月补、学府测验（`Exam_Map`）
- 任务：限时收集（`CollectQuestMap`）、交付 / 超时 / 回收
- 存档读档、等级经验、称号、背包、龙币

---

## 2. 目录与资产地图

```
Source/My_Awaking_Game/
  Public/            # 头文件（对外接口 + 数据结构）
  Private/           # 实现
Content/
  Data/Awake/        # DT_Talent、DT_Class（天赋、职业）
  Data/Quest/        # DT_AcademyTier、DT_QuizTier、DT_Title、DT_QuestCatalog、DT_DeathRule + 对应 S_* 结构
  GAS/               # DT_TalentAbility
  BP/                # 交互类蓝图：BP_Awaking、BP_ExamPortal、BP_LevelPortal、BP_Pickup_*、BP_QuestTrigger
  BP_Player/         # 玩家蓝图：GamePlay/（BP_PlayerBase）、动画/（BP_MyPlayerBase、BP_GA_* 技能蓝图）
  BP_Enemy/          # BP_Monster_A/B、BP_Monster_ExamA/B、BP_MonsterSpawner、BP_AIController
  BP_Boss/           # BP_Boss + 技能蓝图
  UMG/
    PlayerUI/AllUI/  # W_HUD、W_AcademyHub 等总装界面
    TaskUI/          # W_ExamResult、W_QuizResult、W_CollectResult、W_QuestTracker…
    AwakeUI/ EnemyUI/ MapUI/ SettingUI/ SkillBarUI/ PlayerLoginUI/
  Map/
    startMap/LoginScreenMap
    AwakingMap               # 体验 / 觉醒
    OfficialAwakeningMap     # 正式觉醒
    CombatLevel/Arena_Map    # 大考
    CombatLevel/Exam_Map     # 学府测验
    AcademyMap               # 学府
    CollectQuestMap          # 收集任务
    WarriorMap / MageMap / BeasTamerMap   # 职业专属图
docs/                # 设计与接线文档（见第 13 节索引）
```

---

## 3. 架构总览（三条铁律）

1. **C++ 管数据和规则，蓝图管表现和编排。**
   - 计数、判档、发奖、存读档 → C++ 子系统
   - 弹哪个界面、播哪个动画、何时切图 → 蓝图
   - 不要在 UMG 里算数值，也不要在 C++ 里 `CreateWidget`

2. **每类数据只有一个入口。**
   - 加经验只走 `UMyProgressionSubsystem::AddExperience`
   - 加钱只走 `UMyInventorySubsystem::AddGold`
   - 结束考核只走 `UMyArenaSubsystem::FinishRun`
   - 加新系统也照这个来：一个子系统 + 一个入口函数 + 一个广播委托

3. **配置进数据表，代码只读表。**
   - 档位阈值、奖励金额、称号名、地图名都在 `DT_*` / `DA_*` 里
   - 加一档 = 加一行表，不改 C++

**GameInstance 子系统职责**

| 类 | 管什么 | 关键接口 |
|---|---|---|
| `UMyAwakingGameInstance` | 流程阶段、最终属性、天赋/职业选择、待恢复存档 | `GetFlowStage` / `SetFlowStage` / `ResetAwakenData` |
| `UMyArenaSubsystem` | 考核计数、用时、结算、成绩记录 | `BeginRun` / `ReportKill` / `FinishRun` / `RecordExamResult` / `RecordQuizResult` / `GetAcademyName` |
| `UMyQuestSubsystem` | 任务接取、进度、限时、交付回收 | `AcceptQuest` / `ReportProgress` / `TurnInQuest` / `CompleteQuest` |
| `UMyInventorySubsystem` | 25 格背包、龙币、月补月份 | `AddItem` / `AddGold` / `GetGold` / `GetLastStipendMonth` |
| `UMyProgressionSubsystem` | 等级经验、称号、学院积分 | `AddExperience` / `UnlockTitle` / `AddAcademyPoints` |
| `UMySaveSubsystem` | 打包 / 写盘 / 读档 | `SaveToSlot` / `LoadFromSlot` |

**玩家 GAS 技能系统（C++）**
- 属性：`PlayerAbilitySystemAttributeSet`（生命 / 法力 / 攻击 / 防御 / 攻速，带上下限夹取）
- 技能基类：`MyGameplayAbility`（InstancedPerActor、LocalOnly、统一流程、`State.Ability.Activating` 互斥）
- 技能族：`MyBasicAttackAbility`（普攻）、`MySharedAttackAbility`（职业通用）、`MyTalentAbilities`（6 元素）、`MyUltimateAbility`（大招）
- 输入槽：`Input.Attack` / `Input.Skill.Shared` / `Input.Skill.Talent` / `Input.Skill.Ultimate`
- 授予：`GiveAbilityWithInputTag`；天赋 / 职业从 GameInstance 读；大招 `TryGrantUltimate`（体验阶段豁免等级，默认 3 境 1 阶）
- 伤害：`GE_Damage` + `ExecCalc_Damage`（攻击 × 倍率 × 减伤 + 固定，最终取整）
- 效果：`GE_Cooldown` / `GE_Buff` / `GE_DebuffRoot` / `GE_DebuffAttackSpeed` / `GE_DamageOverTime` / `GE_BuffIgnoreDefense` / `GE_BossEnrage`
- 标签：全部原生标签只在 `MyGameplayTags.h` 声明，禁止在蓝图或业务里手写字符串

**怪物与 Boss AI（行为树）**
- 怪物：`AMyMonsterCharacter` + `BT_Monster`；黑板键 `TargetActor` / `bIsDead` / `DistanceToTarget` / `bInChaseRange`；C++ 每 0.5 秒刷新目标；死亡自动 `ReportKill`
- Boss：`AMyBossCharacter` + `BT_Boss`；`BTService_BossPhase` 每 0.25 秒刷新阶段 / 距离 / 射程；`BTTask_BossCastSkill` / `BTTask_BossMelee`
- Boss 招式：`PhaseAbilitySlots` 数组（技能类 + `UnlockPhase`），加招式不改行为树
- 巡逻 / 追击：必须铺 NavMesh；`MoveTo.AcceptableRadius < AttackRange`；`Observer Aborts = Both` 才能被打断
- 死亡气息：只挂 `TargetPlayerIndex`（默认 0 号玩家）

**交互（C++）**
- `AMyPickupActor`、`AMyQuestTriggerActor`

**流程阶段 `EMyFlowStage`**（`MyFlowTypes.h`）
```
Register → Experience → FormalAwakening → QuestRunning → Academy → Arena
```
- 新值**只能往后加**，不能插中间（uint8 存档会错位）
- 「进图弹什么 UI」由 `W_HUD.ApplyFlowStage` + `DT_HudPolicy` 决定，不要在各处零散判断

**结算唯一出口**
```
清图 / 主动退出 / 玩家死亡
  → MyArenaSubsystem.FinishRun(Reason)
  → OnRunFinished 广播
  → W_ArenaCounter / W_HUD / 结果面板
```
- 三条线都可以放心各调一次，重复调用会被 `bRunActive` 拦掉
- 面板只允许在对应地图出现（大考结果在 `Arena_Map`、测验结果在 `Exam_Map`、收集结果在 `CollectQuestMap`）

---

## 4. 命名规范

**资产前缀**

| 前缀 | 类型 | 例子 |
|---|---|---|
| `BP_` | 蓝图 Actor / 蓝图类 | `BP_PlayerBase`、`BP_Monster_A`、`BP_QuestTrigger` |
| `BP_GA_` | 蓝图技能（C++ 技能类的子类） | `BP_GA_Talent_Fire`、`BP_GA_MageAttack` |
| `W_` | UMG 控件蓝图 | `W_HUD`、`W_AcademyHub`、`W_CollectResult` |
| `DT_` | 数据表 | `DT_AcademyTier`、`DT_Title` |
| `DA_` | 数据资产（单个配置） | `DA_Quest_Higanbana`、`DA_Item_*` |
| `S_` | 结构体（新加统一用 `S_`） | `S_AcademyTier`、`S_TitleRow` |
| `ST_` | 旧结构体前缀（历史遗留） | `ST_Class`、`ST_Talent` |
| `E_` | 枚举 | `E_AwakenState`、`E_DeathAction` |
| `GE_` | GameplayEffect | `GE_Damage`、`GE_Buff` |
| `IA_` | EnhancedInput 输入动作 | `IA_AcademyHub`、`IA_AbortExam` |
| `AM_` | 动画蒙太奇 | `AM_Monster_X_Death` |
| `BT_` | 行为树 | `BT_Monster`、`BT_Boss` |
| 大驼峰 + `Map` | 关卡 | `AcademyMap`、`CollectQuestMap` |

> 关卡里战斗图放 `CombatLevel/` 子目录（`Arena_Map`、`Exam_Map`），普通图直接放 `Map/`。

**C++ 命名**
- 类前缀按 UE 约定：`U`（UObject/Subsystem）、`A`（Actor）、`F`（结构体）、`E`（枚举）、`I`（接口）
- 项目自有类型统一 `My` 开头：`AMyPlayerBase`、`UMyQuestSubsystem`、`FMyLevelInfo`
- 文件名与类名一致，一个类一对 `.h/.cpp`
- 日志统一中文 + 系统标签：`UE_LOG(LogTemp, Log, TEXT("[金钱] +%d，当前 %d"), ...)`
- `UFUNCTION` 分类用中文：`Category = "背包|金钱"`、`Category = "考核|成绩"`
- 只读接口用 `BlueprintPure`，有副作用的用 `BlueprintCallable`

**蓝图命名**
- 事件/函数名写动词短语：`InitStipend`、`Refresh`、`ShowResult`、`HandleAcademyPointsChanged`
- 绑定委托的回调统一 `Handle + 委托名`
- 初始化函数统一 `Init + 对象名`

---

## 5. C++ 规范

- **改接口先看头文件**：`Public/` 里的注释说明了每个函数的用途和调用方，照着注释扩展
- **不要在 C++ 里写死文本**：面向玩家的文案进数据表；日志可以写死中文
- **不要跨层调用**：子系统之间用 `GetGameInstance()->GetSubsystem<>()`，不要用 `GetWorld()->GetAuthGameMode()` 这类
- **广播优先**：数据变了就广播委托（`OnGoldChanged`、`OnAcademyPointsChanged`），UI 自己刷新
- **夹值与兜底**：`AddGold` 负数忽略、`AddAcademyPoints` 夹到 ≥0、属性有上限夹持
- **改完必须编译**（见第 12 节），编译通过再让用户进编辑器验证

---

## 6. 蓝图 / UMG 规范

- **一个函数只做一件事**，界面初始化统一拆成 `InitXxx`，不要把所有逻辑堆在 `Construct`
- **数据从子系统取**，UI 只负责显示：
  ```
  Construct → InitXxx → Get Subsystem → Get 值 → SetText
  同时 Add Delegate，数据变化时自动刷新
  ```
- **显示的打开和关闭**：
  - 全屏接管面板用 `SetInputMode_UIOnlyEx`，关闭时必须恢复 `GameAndUI + 鼠标`
  - `In Widget to Focus` **一律留空**，否则会抢键盘焦点导致按键失效
  - 常驻 HUD 用 `Add To Viewport` 一次，之后只切 `Visibility`
- **委托要成对**：`Construct` / `BeginPlay` 里 `Add`，`Destruct` / `EndPlay` 里 `Remove/Clear`
- **数组访问先判断**：`Length > 0` + `IsValidIndex`，避免「无访问 CallFunc_Array_Get_Item」
- **结果面板按地图限制**：不要靠 `FlowStage` 猜，直接用当前关卡名判断

---

## 7. 数据表规范

- **行名 = 主键**：`DT_Title` 的行名就是 `TitleId`，代码/蓝图按行名 `Get Data Table Row` 直接查
- **行名没规律时**（如 `DT_AcademyTier` 的 `NewRow_1...`）：用 `Get Data Table Row Names → ForEachLoop → Get Data Table Row → 比对某一列`，不能直接一步查
- **文案归文案，数字归数字**：`ResultText` 里写的“月补八千龙币”只是展示，金额读 `MonthlyStipend` 列，**绝不解析文本**
- **加字段只加列**，不改已有列含义；旧行没填就留默认值
- **枚举只往后追加**，不插中间
- 已知表：

| 表 | 行结构 | 用途 |
|---|---|---|
| `DT_AcademyTier` | `S_AcademyTier` | 大考档位 → 录取学府；含 `MonthlyStipend` 月补 |
| `DT_QuizTier` | `S_QuizTier` | 学府测验档位；含 `GoldReward` / `PointsReward` |
| `DT_Title` | `S_TitleRow` | 称号：行名 = `TitleId`，显示 `DisplayName` |
| `DT_QuestCatalog` | `S_QuestCatalogRow` | 任务目录 |
| `DT_DeathRule` | `S_DeathRuleRow` | 死亡规则（按 FlowStage 分流） |
| `DT_Talent` / `DT_Class` | `ST_Talent` / `ST_Class` | 觉醒天赋 / 职业 |
| `DT_TalentAbility` | — | 天赋 → 技能类映射 |

---

## 8. GAS 规范

- **Multiplicitive 修饰符传的是乘数因子**：想 +20% 就传 `1.2`，不是 `0.2`；传 0 会把属性清零
- 属性修改统一走 ASC：`ApplyModToAttribute` / `SetNumericAttributeBase`，不要直接写内存
- 属性初始化由 `GE_InitAttributes_FromGameInstance` 用 6 条 SetByCaller 灌（HP/MP/攻击/防御等），标签要对上
- 身份区分靠标签：玩家 `State.Team.Ally`，没带标签又持有 ASC 的一律当敌人
- 技能授予走 `GiveAbilityWithInputTag`；大招 `TryGrantUltimate` 里体验阶段无视等级，其它阶段看境界阶数
- 蒙太奇里的 Slot 名必须是 `DefaultSlot`，否则静默不播

---

## 9. 存档规范

- **槽名统一 `AutoSave`**（`Saved/SaveGames/AutoSave.sav`），不要新起槽名
- 加一个存档字段的固定 4 步：
  1. `MySaveGame.h` 加 `UPROPERTY` 字段
  2. 对应子系统加 `GetXxx` / `RestoreXxx`
  3. `MySaveSubsystem::BuildSaveObject` 里打包
  4. `MySaveSubsystem::LoadFromSlot` 里恢复
- 存档前先改内存、再 `SaveToSlot`；切关卡（`OpenLevel`）之前必须已经存完
- 旧档缺新字段是正常的（默认值），不要为兼容写迁移代码

---

## 10. 关键约定与踩坑清单

| 事项 | 约定 |
|---|---|
| 月补 | 每月一次，月份 key 为 `"YYYY-MM"`，存在 `LastStipendMonth`；金额读 `DT_AcademyTier.MonthlyStipend`，按 `GetAcademyName()` 匹配 `AcademyName` 列 |
| 预览模式 | 按 Z 查看结果时 `Preview = true`，**不发奖、不记录、不推进任务** |
| 体验阶段濒死 | 血量归 0 锁回 1 血并弹提示，只有 `Arena` / 正式阶段才真死 |
| 拾取 | `AMyPickupActor.bRequireQuestActive` 默认 `false`，任务限制靠蓝图显式控制 |
| 收集任务 | 凑满自动完成并扣目标数；不足时走 `TurnInQuest` 交付，扣全部并给失败经验；0 个不许交付 |
| 任务切图 | `BP_QuestTrigger` 只接任务 + 改阶段，切图交给 `BP_LevelPortal` |
| 结果面板 | 只在自己对应的地图显示；关闭后 5 秒 Collapsed，别用短时间 Delay 卡住玩家 |
| 输入模式 | `SetInputMode_UIOnlyEx` 必须有人负责恢复；`WidgetToFocus` 留空 |
| 属性乘 0 | 所有 Multiplicitive 修饰符检查是否为 `1.f + 增量` |
| 怪物移动 | `BTTask_MoveTo` 的 `AcceptableRadius` 必须小于攻击距离，否则原地抽搐 |
| 巡逻 | 需要 NavMesh；行为树 `Observer Aborts = Both` 才能被玩家打断巡逻 |
| 数据表查行 | 行名不是主键时用 RowNames 遍历，别用 `Get Data Table Row` 猜行名 |
| 重觉醒 | `BP_MyGameInstance.ResetAwakenProgress` 必须先调 C++ `ResetAwakenData`（清最终属性 / 技能类 / 读档残留），再清蓝图 `AwakenState` / `SelectedTalent` / `SelectedClass`；调用顺序必须在 `OpenLevel` 之前，否则新关卡玩家会把旧天赋 / 职业 / 属性重新装回去 |

---

## 11. 常见任务操作手册

**加一个新系统（推荐拆法）**
1. `Public/MyXxxSubsystem.h`：定义委托 + 数据 + 一个入口函数 + 一个只读快照
2. `Private/MyXxxSubsystem.cpp`：实现入口，内部改数据后广播
3. 需要存档 → 按第 9 节 4 步接入
4. 蓝图：`Get Game Instance → Get Subsystem (My Xxx Subsystem)` 调接口，UI 绑委托刷新

**加一个 UI 面板**
1. `W_` 建控件，拆 `InitXxx` / `Refresh` / `ShowResult`
2. 数据全部从子系统取
3. `Construct` 里 Add Delegate，`Destruct` 里 Remove
4. 显示走 `Set Visibility`，不要反复 `CreateWidget`

**加一个存档字段** → 第 9 节

**加一个技能**
1. 新技能类继承 `MyGameplayAbility`（或蓝图子类 `BP_GA_*`）
2. 配冷却 `GE_Cooldown`、伤害 `GE_Damage`
3. 授予：`GiveAbilityWithInputTag`，输入标签在 `MyGameplayTags.h`
4. 数值进 `docs/技能数值总览.md` 对齐

**加一个任务**
1. `DA_Quest_*` 配数据资产（目标、数量、限时、奖励）
2. `DT_QuestCatalog` 加一行（行名 = 任务 ID）
3. 世界放 `BP_QuestTrigger`（接任务）或 `AMyPickupActor`（收集物）
4. 结果面板不需要改，`W_CollectResult` 会自动接

**提交与备份**
1. `git add -A`
2. `git commit -m "feat: 说明"`（类型：`feat` / `fix` / `docs` / `chore`）
3. `git push`

---

## 12. 编译与调试

**编译（PowerShell，本机引擎路径已核对为 `C:\Program Files\Epic Games\UE_5.3`）**
```powershell
& "C:\Program Files\Epic Games\UE_5.3\Engine\Build\BatchFiles\Build.bat" `
  My_Awaking_GameEditor Win64 Development `
  -Project="C:\UE_Projects\My_Awaking_Game\My_Awaking_Game.uproject" -WaitMutex
```

**游戏内调试命令**（`MyPlayerBase` 的 Exec，控制台输入）
| 命令 | 作用 |
|---|---|
| `DebugAddGold 5000` | 加龙币，背包实时刷新 |
| `DebugAddPoints 100` | 加学院积分，学府管家实时刷新 |
| `KillAllEnemies` | 清场，用于快速验证结算 |

**日志关键词**
- `[金钱]`、`[学院积分]`、`[月补]`、`[存档]`、`[任务]`、`[拾取]`、`[考核]`、`[大招]`、`[状态]`

---

## 13. 文档索引（先读这几份）

| 文档 | 什么时候读 |
|---|---|
| `docs/项目功能与系统总览.md` | 想知道「有哪些系统、谁实现的」 |
| `docs/C++部分_清单与扩展指南.md` | 改 C++ 之前 |
| `docs/蓝图部分_清单与扩展指南.md` | 接蓝图之前 |
| `docs/游戏进程_职责分工与实现方案.md` | 加新流程 / 改阶段 |
| `docs/11.5_考核与学府流程设计.md` | 改大考、测验、学府 |
| `docs/11.5_蓝图搭建步骤.md` | 查存档 / 流程的具体接线 |
| `docs/UMG控件整理.md` | 找界面归属 |
| `docs/技能系统_玩家与Boss技能修改指南.md` | 改技能 |
| `docs/技能数值总览.md` | 对数值（在用，2026-10-26 版；`技能数值总表.md` 是 10-23 的旧版，仅作参考） |

---

## 14. 不要做的事

- ❌ 不要解析 `ResultText` 这类展示文本取数值
- ❌ 不要在 UMG 里做数值计算、判档、发奖
- ❌ 不要新起存档槽名（统一 `AutoSave`）
- ❌ 不要在 `FlowStage` 枚举中间插入新值
- ❌ 不要在 `Construct` 里 `SetInputMode_UIOnlyEx` 却不恢复
- ❌ 不要给 `In Widget to Focus` 接控件
- ❌ 不要重复授予同一技能（先查 `GetAbilityClassForInputTag`）
- ❌ 不要把乘法修饰符当成「加百分比」传 0.2
- ❌ 不要删除带 `_Backup` 的目录，除非确认过没有引用
- ❌ 不要在没有编译验证的情况下报告「已修好」

---

## 15. 联机预留与禁区

> 当前项目是单机原型，**没有实现任何联机接口**。下面这些只是故意留的「预留点」或明确的单机声明。
> 改东西时不要为了单机方便把它们拆掉；真要做联机时，也按这里指的方向改。

**预留点（保持原样）**

1. ASC 已按 `SetIsReplicated(true)` + `Mixed` 复制模式创建（`AMyPlayerBase`、`AMyBossCharacter`）——不要换成裸 `UAbilitySystemComponent`，也不要改复制模式
2. 技能的网络策略只在基类 `UMyGameplayAbility` 改（`NetExecutionPolicy`），不要每个技能单独写；现在的 `LocalOnly` 是单机声明，联机时统一改成 `LocalPredicted`
3. Actor 的复制统一在 C++ 基类加 `bReplicates`，不要在蓝图里逐个勾
4. 子系统数据目前是「本地权威」（背包 / 任务 / 等级 / 考核都存在 GameInstance），联机时要迁到服务器侧的 GameState / PlayerState；**UI 只认委托、不直接摸数据**这条不要破坏，迁移时 UI 才不用改
5. 敌我识别只靠 GameplayTags（`State.Team.Ally`），不要用 Cast / 实例指针判断阵营
6. 「只针对 0 号玩家」的参数（`TargetPlayerIndex`、`GetPlayerPawn(0)`）要集中处理，不要散落在业务逻辑里

**禁区**

- ❌ 不要把 `GetPlayerPawn(0)` / `GetPlayerController(0)` 写进核心玩法逻辑（服务器和客户端的语义不同）
- ❌ 不要在单机功能里直接读写别的玩家 / 别的 Actor 的 PlayerState
- ❌ 不要为了「单机跑得快」删掉已有的 GameplayTags 阵营判断、委托广播、数据表配置

**明确是单机、联机时要补的地方**

- `AMyMonsterCharacter` 的 ASC 没有复制（注释已写「单机游戏，不需要复制」）
- 所有 Actor 目前都没有 `bReplicates = true`
- Boss 死亡气息只挂 0 号玩家（`TargetPlayerIndex`）
