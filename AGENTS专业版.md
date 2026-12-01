# AGENTS.md（专业版）

> 本文件是 `AGENTS.md` 的工程规范版本，面向 AI 协作者与引擎 / Gameplay 程序员。
> 内容与普通版等价，表述采用 Unreal Engine 与游戏工程领域的标准术语（首次出现保留英文原名）。
> **修改任何运行时（Runtime）或编辑器（Editor）资产前，先完成第 4、5、11、12 节的约束核对。**

---

## 1. 项目概览

| 项 | 内容 |
|---|---|
| 项目代号 | `My_Awaking_Game` |
| 项目类型 | 都市异能 + 玄幻修仙 IP 衍生的单机垂直切片（Vertical Slice） |
| 长期目标 | 开放世界多人在线（Open-World Multiplayer）；现阶段不实现网络同步，但架构必须保持可演进 |
| 核心循环 | 觉醒天赋 → 大考 → 选择学府 → 学府任务（开学检测 / 收集任务） |
| 引擎版本 | Unreal Engine 5.3 |
| 集成开发环境 | Visual Studio 2022 |
| 语言 | C++17 / 蓝图（Blueprint）/ UMG |
| 版本管理 | Git（私有 GitHub：https://github.com/X97K/-0.1-） |

**设计目标**：每个 Gameplay 循环阶段必须可独立演示、可独立拆除，因此系统之间通过子系统（Subsystem）+ 数据表（DataTable）解耦，禁止硬编码交叉调用。

---

## 2. 技术栈与构建目标

**模块**
- 运行时模块：`My_Awaking_Game`
- 公开依赖：`Core`、`CoreUObject`、`Engine`、`InputCore`、`EnhancedInput`、`GameplayAbilities`、`GameplayTags`、`GameplayTasks`、`AIModule`
- UE5 中行为树（Behavior Tree）、黑板（Blackboard）、AI 控制器（AIController）均位于 `AIModule`，不存在独立的 `BehaviorTree` 模块

**插件**
| 插件 | 作用 |
|---|---|
| `GameplayAbilities` | GAS 运行时：能力系统组件（ASC）、属性集（AttributeSet）、游戏效果（GameplayEffect）、游戏能力（GameplayAbility） |
| `EnhancedInput`（模块依赖） | 输入动作（Input Action）/ 输入映射上下文（Input Mapping Context） |
| `PythonScriptPlugin` | Editor 侧 Python 自动化；仅用于排障 / 批量导出，不参与 Runtime |
| `TAPython` | Editor 侧 Python 工具面板（QueryTools / ShelfTools）；项目无自定义业务工具 |
| `ModelingToolsEditorMode` | 仅编辑器使用的建模工具 |

**构建目标**
- 编辑器目标：`My_Awaking_GameEditor`
- 平台 / 配置：`Win64 Development`
- 构建系统：Unreal Build Tool（UBT，`Build.bat`）

---

## 3. 仓库与资产拓扑

```
Source/My_Awaking_Game/
  Public/                  # 头文件：对外契约、USTRUCT / UENUM / 委托声明
  Private/                 # 实现
Content/
  Data/Awake/              # DT_Talent、DT_Class
  Data/Quest/              # DT_AcademyTier、DT_QuizTier、DT_Title、DT_QuestCatalog、DT_DeathRule
  GAS/                     # DT_TalentAbility
  BP/                      # 交互类 Actor：BP_Awaking、BP_ExamPortal、BP_LevelPortal、BP_Pickup_*、BP_QuestTrigger
  BP_Player/GamePlay/      # BP_PlayerBase
  BP_Player/动画/          # BP_MyPlayerBase、BP_GA_*（动画蓝图 / 技能蓝图）
  BP_Enemy/                # BP_Monster_A/B、BP_Monster_ExamA/B、BP_MonsterSpawner、BP_AIController
  BP_Boss/                 # BP_Boss + Boss 技能蓝图
  UMG/PlayerUI/AllUI/      # W_HUD、W_AcademyHub（控件组装根节点）
  UMG/TaskUI/              # W_ExamResult、W_QuizResult、W_CollectResult、W_QuestTracker…
  UMG/{AwakeUI,EnemyUI,MapUI,SettingUI,SkillBarUI,PlayerLoginUI}/
  Map/
    startMap/LoginScreenMap
    AwakingMap / OfficialAwakeningMap
    CombatLevel/Arena_Map        # 大考
    CombatLevel/Exam_Map         # 学府测验
    AcademyMap / CollectQuestMap
    WarriorMap / MageMap / BeasTamerMap
docs/                      # 设计与接线文档
```

---

## 4. 架构原则

### 4.1 分层职责（Layered Responsibility）
- **C++ 持有状态与规则**：计数、阈值判定、奖励结算、持久化（Persistence）全部由子系统实现
- **蓝图持有表现与编排**：控件生命周期、关卡切换（Level Transition）、动画 / 特效编排
- **UMG 不参与数值计算**；C++ 不调用 `CreateWidget`

### 4.2 单一数据源（Single Source of Truth）
每类数据只允许一个变更入口（Mutation Entry Point）：
- 经验 → `UMyProgressionSubsystem::AddExperience`
- 货币 → `UMyInventorySubsystem::AddGold`
- 考核结算 → `UMyArenaSubsystem::FinishRun`
- 新系统采用相同模式：**一个子系统 + 一个入口函数 + 一个多播委托（Multicast Delegate）**

### 4.3 数据驱动配置（Data-Driven Configuration）
- 阈值、奖励、称号、地图路由全部落在 `DT_*` / `DA_*`
- 新增档位 = 新增数据表行，不新增 C++ 分支

---

## 5. 运行时系统

### 5.1 游戏实例子系统（GameInstance Subsystem）

| 类 | 持有的状态 | 主要接口 |
|---|---|---|
| `UMyAwakingGameInstance` | 流程阶段、最终属性、天赋 / 职业选择、待恢复存档 | `GetFlowStage` / `SetFlowStage` / `ResetAwakenData` |
| `UMyArenaSubsystem` | 考核计数、用时、结算、成绩记录 | `BeginRun` / `ReportKill` / `FinishRun` / `RecordExamResult` / `RecordQuizResult` / `GetAcademyName` |
| `UMyQuestSubsystem` | 任务接取、进度、限时、交付 / 回收 | `AcceptQuest` / `ReportProgress` / `TurnInQuest` / `CompleteQuest` |
| `UMyInventorySubsystem` | 25 格背包、龙币、上次月补月份 | `AddItem` / `AddGold` / `GetGold` / `GetLastStipendMonth` |
| `UMyProgressionSubsystem` | 等级 / 经验、称号、学院积分 | `AddExperience` / `UnlockTitle` / `AddAcademyPoints` |
| `UMySaveSubsystem` | 序列化 / 存档槽读写 | `SaveToSlot` / `LoadFromSlot` |

### 5.2 流程状态机（Flow State Machine）
`EMyFlowStage`（`MyFlowTypes.h`）

```
Register → Experience → FormalAwakening → QuestRunning → Academy → Arena
```

- 枚举值**只允许追加（Append）**，禁止插入（Insert）——uint8 持久化会导致旧档错位
- 进图 UI 路由由 `W_HUD.ApplyFlowStage` + `DT_HudPolicy` 统一裁决，禁止在业务节点散落阶段判断

### 5.3 战斗与 GAS（玩家）

| 层 | 实现 |
|---|---|
| AttributeSet | `PlayerAbilitySystemAttributeSet`：Health / Mana / Attack / Defense / AttackSpeed，`PreAttributeChange` 夹取 |
| Ability 基类 | `UMyGameplayAbility`：InstancedPerActor + LocalOnly + 统一流程（激活 → 消耗 → 冷却 → Montage → 结算 → 结束） |
| Ability 族 | `MyBasicAttackAbility` / `MySharedAttackAbility` / `MyTalentAbilities`（6 元素）/ `MyUltimateAbility` / Boss Ability Family |
| Input Tags | `Input.Attack` / `Input.Skill.Shared` / `Input.Skill.Talent` / `Input.Skill.Ultimate` |
| Grant | `GiveAbilityWithInputTag`；Talent / Class 来自 GameInstance；Ultimate 由 `TryGrantUltimate` 按 Realm / Stage 解锁（Experience 阶段豁免） |
| Damage | `GE_Damage` → `ExecCalc_Damage`：`Attack × Multiplier × Mitigation + FlatDamage`，输出前 `RoundToFloat` |
| Effects | `GE_Cooldown` / `GE_Buff` / `GE_DebuffRoot` / `GE_DebuffAttackSpeed` / `GE_DamageOverTime` / `GE_BuffIgnoreDefense` / `GE_BossEnrage` / `GE_DeathAura` |
| Tag 字典 | 所有 Native GameplayTag 仅在 `MyGameplayTags.h` 声明 |

### 5.4 AI（怪物 / Boss）

| 对象 | 资产 | 说明 |
|---|---|---|
| 怪物 | `AMyMonsterCharacter` + `BT_Monster` | 巡逻 → 追击 → 近战；黑板 `TargetActor` / `bIsDead` / `DistanceToTarget` / `bInChaseRange`；0.5s 刷新目标；死亡 `HandleDeath → ReportKill` |
| Boss | `AMyBossCharacter` + `BT_Boss` | 固定炮台；`BTService_BossPhase` 0.25s 刷新 Target / Distance / Phase / bInRange；`BTTask_BossCastSkill` 放招；`BTTask_BossMelee` 近战 |
| Boss 招式 | `PhaseAbilitySlots` | 数组项 = `AbilityClass` + `UnlockPhase`；加招不改 BT |
| 阶段 | `Phase2HealthThreshold` / `Phase3HealthThreshold` | 默认 1500 / 800；狂暴 50% 血触发 `GE_BossEnrage` |
| 死亡气息 | `GE_DeathAura` | 180 秒；仅挂 `TargetPlayerIndex`（默认 0 号玩家） |
| 约束 | NavMesh / AcceptableRadius / Observer Aborts | 巡逻要 NavMesh；`AcceptableRadius < AttackRange`；打断巡逻需 `Observer Aborts = Both` |

### 5.5 交互
- `AMyPickupActor`：基于重叠（Overlap）的拾取，可上报任务进度
- `AMyQuestTriggerActor`：接取任务 + 阶段切换（不负责关卡切换）

### 5.6 结算单一出口（Settlement Single Exit）
```
清图 / 主动退出 / 玩家死亡
  → MyArenaSubsystem.FinishRun(Reason)
  → OnRunFinished（多播）
  → W_ArenaCounter / W_HUD / 结果控件
```
- 三个调用点可重复调用，由 `bRunActive` 保证幂等
- 结果控件受地图约束：大考 → `Arena_Map`；测验 → `Exam_Map`；收集 → `CollectQuestMap`

---

## 6. 命名规范

**资产前缀**

| 前缀 | 资产类型 | 示例 |
|---|---|---|
| `BP_` | 蓝图 Actor / 蓝图类 | `BP_PlayerBase`、`BP_Monster_A` |
| `BP_GA_` | 技能蓝图（C++ 技能类子类） | `BP_GA_Talent_Fire` |
| `W_` | UMG 控件蓝图 | `W_HUD`、`W_CollectResult` |
| `DT_` | 数据表 | `DT_AcademyTier` |
| `DA_` | 数据资产 | `DA_Quest_Higanbana` |
| `S_` | 用户自定义结构体（新资产统一前缀） | `S_AcademyTier` |
| `ST_` | 历史遗留结构体前缀 | `ST_Class`、`ST_Talent` |
| `E_` | 枚举 | `E_AwakenState` |
| `GE_` | 游戏效果 | `GE_Damage`、`GE_Buff` |
| `IA_` | 增强输入动作 | `IA_AcademyHub` |
| `AM_` | 动画蒙太奇（Anim Montage） | `AM_Monster_X_Death` |
| `BT_` | 行为树 | `BT_Monster`、`BT_Boss` |
| 大驼峰 + `Map` | 关卡 | `AcademyMap`、`CollectQuestMap` |

**C++ 规范**
- UE 前缀：`U` / `A` / `F` / `E` / `I`
- 项目自有类型统一 `My` 前缀：`AMyPlayerBase`、`UMyQuestSubsystem`、`FMyLevelInfo`
- 文件名 = 类名（一 `.h` / 一 `.cpp`）
- 日志：中文 + 系统标签，如 `UE_LOG(LogTemp, Log, TEXT("[金钱] +%d，当前 %d"), ...)`
- `UFUNCTION` 分类使用中文域：`Category = "背包|金钱"`
- 只读接口 → `BlueprintPure`；有副作用 → `BlueprintCallable`

**蓝图规范**
- 函数 / 事件使用动词短语：`InitStipend`、`Refresh`、`ShowResult`
- 委托回调统一 `Handle + 委托名`
- 初始化函数统一 `Init + 对象名`

---

## 7. C++ 工程规范

- 修改接口前先阅读 `Public/` 头文件注释（已注明用途与调用方）
- 面向玩家的文本禁止硬编码，必须进数据表 / 数据资产；日志允许硬编码中文
- 子系统间访问统一 `GetGameInstance()->GetSubsystem<>()`，禁止 `GetWorld()->GetAuthGameMode()`
- 状态变更优先广播委托（`OnGoldChanged`、`OnAcademyPointsChanged`），由 UI 自行刷新
- 所有变更接口带夹值 / 守卫：负值忽略、下限夹持、属性上限限制
- 修改后必须通过 UBT 构建（第 14 节），编译通过后才允许进入编辑器验证

---

## 8. 蓝图与 UMG 规范

- **单一职责**：控件初始化拆分为 `InitXxx` / `Refresh` / `ShowResult`，禁止全部堆在 `Construct`
- **数据拉取模式**：
  ```
  Construct → InitXxx → 获取子系统 → 查询数值 → SetText
  绑定委托（数据变更自动刷新）
  ```
- **输入模式**：
  - 全屏模态 → `SetInputMode_UIOnlyEx`，关闭时必须恢复 `GameAndUI + ShowMouseCursor`
  - `In Widget to Focus` **必须留空**（否则抢占键盘焦点）
  - 常驻 HUD → 一次 `Add To Viewport`，后续仅切换 `Visibility`
- **委托生命周期**：`Construct` / `BeginPlay` 绑定，`Destruct` / `EndPlay` 解绑 / 清空
- **数组安全**：访问前 `Length > 0` + `IsValidIndex`，避免 `CallFunc_Array_Get_Item` 空访问
- **结果控件门控**：以当前关卡名判定，不以流程阶段猜测

---

## 9. 数据模式与数据表规范

- **行名 = 主键（Row Name = Primary Key）**：`DT_Title` 的行名即 `TitleId`，可直接 `Get Data Table Row`
- **非主键行名**（如 `DT_AcademyTier.NewRow_1`）：必须 `Get Data Table Row Names → ForEachLoop → Get Data Table Row → 比对某一列`
- **展示文本 ≠ 数值数据**：`ResultText` 仅用于展示，金额读 `MonthlyStipend`；禁止字符串解析
- **模式演进（Schema Evolution）**：只允许新增列；旧行保留默认值
- **枚举演进**：只允许追加

| 数据表 | 行结构 | 用途 |
|---|---|---|
| `DT_AcademyTier` | `S_AcademyTier` | 大考档位 → 学府；含 `MonthlyStipend` |
| `DT_QuizTier` | `S_QuizTier` | 学府测验档位；含 `GoldReward` / `PointsReward` |
| `DT_Title` | `S_TitleRow` | 称号；行名 = `TitleId` |
| `DT_QuestCatalog` | `S_QuestCatalogRow` | 任务目录 |
| `DT_DeathRule` | `S_DeathRuleRow` | 按流程阶段分流死亡规则 |
| `DT_Talent` / `DT_Class` | `ST_Talent` / `ST_Class` | 觉醒 / 职业配置 |
| `DT_TalentAbility` | — | 天赋 → 技能类映射 |

---

## 10. GAS 规范

- `EGameplayModOp::Multiplicitive` 的修饰值（Modifier Value）是**乘数因子**：+20% 传 `1.2`；传 `0` 会将属性归零
- 属性变更必须走 ASC：`ApplyModToAttribute` / `SetNumericAttributeBase`，禁止直接写内存
- 属性初始化：`GE_InitAttributes_FromGameInstance` 通过 6 条 `SetByCaller` 注入（生命 / 法力 / 攻击 / 防御等），标签必须严格对齐
- 阵营识别：依赖 GameplayTag（玩家 → `State.Team.Ally`）；拥有 ASC 且无友方标签视为敌方
- 技能授予：`GiveAbilityWithInputTag`；大招由 `TryGrantUltimate` 控制（体验阶段跳过等级检查）
- 动画蒙太奇插槽（Slot）必须为 `DefaultSlot`，否则静默不播放

---

## 11. 持久化管线（Persistence Pipeline）

- 唯一存档槽：`AutoSave`（`Saved/SaveGames/AutoSave.sav`）
- 新增持久化字段的标准 4 步：
  1. `MySaveGame.h` 添加 `UPROPERTY`
  2. 对应子系统添加 `GetXxx` / `RestoreXxx`
  3. `MySaveSubsystem::BuildSaveObject` 打包
  4. `MySaveSubsystem::LoadFromSlot` 恢复
- 写入顺序：先更新运行时状态 → 再 `SaveToSlot` → 最后 `OpenLevel`
- 旧档缺失新字段属于预期行为（默认值），禁止为兼容编写迁移补丁（Migration Hack）

---

## 12. 联机预留接口规范（Networking Readiness & Constraints）

> 当前为单机原型，**未实现任何网络接口（Networking Interface）**。
> 以下内容定义的是「预留点」与「改造边界」：现有代码故意保持网络友好，协作者不得为单机便利破坏这些结构。

### 12.1 预留点清单（Reserved Points）

| # | 预留点 | 当前位置 | 当前状态 | 联机改造方向 |
|---|---|---|---|---|
| 1 | ASC 复制模式 | `AMyPlayerBase` / `AMyBossCharacter` 构造函数 | `SetIsReplicated(true)` + `EGameplayEffectReplicationMode::Mixed` | 保持；不要改成裸 `UAbilitySystemComponent`，不要改复制模式 |
| 2 | 技能网络执行策略 | `UMyGameplayAbility` 基类 | `NetExecutionPolicy = LocalOnly` | 统一在基类改为 `LocalPredicted`，禁止逐个技能单独改 |
| 3 | Actor 复制开关 | 所有 C++ 基类 | 尚未设置 `bReplicates = true` | 统一在 C++ 基类开启，禁止在蓝图逐个勾选 |
| 4 | 状态归属 | 各 GameInstance 子系统 | 客户端本地权威（Local Authority） | 全局状态迁 `GameState`，个人状态迁 `PlayerState`；UI 仅依赖委托，迁移时 UI 不改 |
| 5 | 阵营判定 | `MyGameplayTags` | 仅依赖 `State.Team.Ally` 标签 | 保持标签判定，禁止用 Cast / 实例指针判断敌我 |
| 6 | 0 号玩家限定参数 | `AMyBossCharacter::TargetPlayerIndex`、`GetPlayerPawn(0)` | 只服务 0 号玩家 | 集中改为遍历 `PlayerArray`，禁止散落在业务逻辑 |
| 7 | 交互判定 | `AMyPickupActor` / `AMyQuestTriggerActor` | Overlap 直接生效 | 拾取 / 接任务改为服务器权威判定（Server RPC 或服务器端 Overlap） |
| 8 | 属性初始化来源 | `GE_InitAttributes_FromGameInstance` | 从 GameInstance 的最终属性灌注 | 改为服务器权威下发，禁止客户端各自初始化 |

### 12.2 接口契约（Interface Contract）

以下函数是系统之间的稳定契约，联机改造时应**保留签名**，只替换内部实现或调用位置：

- `UMyInventorySubsystem::AddGold` / `SpendGold` / `GetGold`
- `UMyProgressionSubsystem::AddExperience` / `AddAcademyPoints`
- `UMyArenaSubsystem::BeginRun` / `ReportKill` / `FinishRun` / `RecordExamResult` / `RecordQuizResult`
- `UMyQuestSubsystem::AcceptQuest` / `ReportProgress` / `TurnInQuest` / `CompleteQuest`
- `UMySaveSubsystem::SaveToSlot` / `LoadFromSlot`

**理由**：UI 与蓝图只依赖这些入口和委托。联机改造时把「本地子系统」替换为「服务器权威 + 复制代理」，上层无需重写。

### 12.3 禁止事项（Prohibited）

- ❌ 核心玩法逻辑依赖 `GetPlayerPawn(0)` / `GetPlayerController(0)`（服务器与客户端语义不同）
- ❌ 单机功能直接读写其他玩家的 `PlayerState` / `Pawn`
- ❌ 为单机性能删除已有的 GameplayTag 阵营判定、委托广播、数据表配置
- ❌ 把状态塞进 UI 控件或 Actor 临时变量（必须回到子系统，否则联机时无法迁移）

### 12.4 已知的单机实现（Known Single-Player-Only）

- `AMyMonsterCharacter` 的 ASC 未启用复制（源码注释已声明「单机游戏，不需要复制」）
- 所有 Actor 尚未设置 `bReplicates = true`，当前 ASC 的 `SetIsReplicated` 实际不产生同步
- Boss 死亡气息仅作用于 0 号玩家（`TargetPlayerIndex`）
- 技能统一 `LocalOnly`，无客户端预测（Client Prediction）
- 存档为本地单槽 `AutoSave`，无服务器侧持久化

### 12.5 联机改造检查表（Checklist）

正式启动联机改造时，按顺序核对：

1. 在 C++ 基类开启 `bReplicates`，确认 Actor 复制与网络相关性（Net Relevancy）
2. 将 `UMyGameplayAbility::NetExecutionPolicy` 改为 `LocalPredicted`
3. 把全局状态（考核、任务目录）迁至 `GameState`，个人状态（背包、养成）迁至 `PlayerState`
4. 为交互 Actor 增加服务器权威判定（Server RPC / 服务器 Overlap）
5. 把 `GetPlayerPawn(0)` 类调用改为遍历玩家列表
6. 将本地 `AutoSave` 替换为服务器侧持久化或按玩家的独立存档
7. 回归验证：UI 委托仍能正常刷新，且客户端不再直接改权威状态

---

## 13. 已知陷阱与反模式（Known Pitfalls / Anti-Patterns）

| 领域 | 约束 |
|---|---|
| 月补 | 每月一次，键为 `"YYYY-MM"`，存 `LastStipendMonth`；金额读 `DT_AcademyTier.MonthlyStipend`，按 `GetAcademyName()` 匹配 `AcademyName` |
| 预览模式 | 按 Z 查看结果时 `Preview = true`：不发奖、不记录、不推进任务 |
| 致命伤害（体验阶段） | 生命归零锁回 1 点并弹提示；仅 `Arena` / 正式阶段允许真死 |
| 拾取 | `AMyPickupActor.bRequireQuestActive` 默认 `false`；任务限制由蓝图显式控制 |
| 收集任务 | 数量达标自动完成并扣目标数；不足时 `TurnInQuest` 全扣并给失败经验；0 个禁止交付 |
| 关卡切换 | `BP_QuestTrigger` 只接任务 + 改阶段；切换由 `BP_LevelPortal` 负责 |
| 结果控件 | 仅在本地图显示；关闭后 5 秒折叠（Collapsed），禁止长时间 Delay 阻塞操作 |
| 输入模式 | `SetInputMode_UIOnlyEx` 必须成对恢复；`WidgetToFocus` 留空 |
| 乘法修饰符 | 必须校验是否为 `1.f + 增量` |
| 怪物移动 | `AcceptableRadius < AttackRange`，否则原地抖动 |
| 巡逻 | 需要 NavMesh；行为树 `Observer Aborts = Both` 才能被战斗打断 |
| 数据表查询 | 行名非主键时必须遍历行名，禁止猜行名 |
| 重觉醒重置 | `ResetAwakenProgress`（蓝图）→ `ResetAwakenData`（C++，清 Final Attributes / Ability Classes / Pending Restore）→ 清蓝图枚举与结构体 → `OpenLevel`；顺序不可颠倒，否则新关卡 Player BeginPlay 会重新授予旧 Ability / Attribute |

**硬性禁止**

- ❌ 解析 `ResultText` 等展示文本获取数值
- ❌ UMG 内做数值计算 / 档位判定 / 奖励发放
- ❌ 新建存档槽名（统一 `AutoSave`）
- ❌ 在 `EMyFlowStage` 中间插入枚举值
- ❌ `Construct` 中 `SetInputMode_UIOnlyEx` 不恢复
- ❌ `In Widget to Focus` 接控件
- ❌ 重复授予同一技能（先查 `GetAbilityClassForInputTag`）
- ❌ 将乘法修饰符当加法使用（传 0.2 表示 +20%）
- ❌ 删除带 `_Backup` 的目录（未确认引用前）
- ❌ 未经构建验证即报告「已修复」

---

## 14. 构建、调试与验证

**构建（PowerShell，本机引擎路径已核对）**
```powershell
& "C:\Program Files\Epic Games\UE_5.3\Engine\Build\BatchFiles\Build.bat" `
  My_Awaking_GameEditor Win64 Development `
  -Project="C:\UE_Projects\My_Awaking_Game\My_Awaking_Game.uproject" -WaitMutex
```

**控制台命令（Exec，`AMyPlayerBase`）**
| 命令 | 作用 |
|---|---|
| `DebugAddGold 5000` | 增加龙币，背包实时刷新 |
| `DebugAddPoints 100` | 增加学院积分，学府管家实时刷新 |
| `KillAllEnemies` | 清场，用于结算快速验证 |

**日志标签**
`[金钱]`、`[学院积分]`、`[月补]`、`[存档]`、`[任务]`、`[拾取]`、`[考核]`、`[大招]`、`[状态]`

**验证清单**
1. UBT 构建成功（0 Error）
2. PIE 进入对应地图，关键控件正常 Construct / Destruct
3. 委托绑定无空访问，数据变更 UI 实时刷新
4. 存档后重启 / 跨关卡，数据一致
5. 联机预留点（第 12 节）未被破坏

**版本管理（GitHub Private）**

- Remote：`https://github.com/X97K/-0.1-`，分支 `main`
- 提交规范：`feat:` / `fix:` / `docs:` / `chore:`
- 未入库：`Intermediate`、`Saved`、`Binaries`、`.vs`、第三方素材、超过 100 MB 的压缩包

---

## 15. 文档索引

| 文档 | 使用时机 |
|---|---|
| `docs/项目功能与系统总览.md` | 系统清单 / 归属 |
| `docs/C++部分_清单与扩展指南.md` | 修改 C++ 前 |
| `docs/蓝图部分_清单与扩展指南.md` | 蓝图接线前 |
| `docs/游戏进程_职责分工与实现方案.md` | 流程 / 阶段扩展 |
| `docs/11.5_考核与学府流程设计.md` | 大考 / 测验 / 学府 |
| `docs/11.5_蓝图搭建步骤.md` | 存档 / 流程接线 |
| `docs/UMG控件整理.md` | 控件归属 |
| `docs/技能系统_玩家与Boss技能修改指南.md` | 技能修改 |
| `docs/技能数值总览.md` | 数值对齐（2026-10-26 版；`技能数值总表.md` 为 10-23 旧版） |

---

## 16. 完成定义（Definition of Done）

一个变更只有同时满足以下条件才视为完成：

1. **架构**：未引入跨层调用；数据变更仍走唯一入口
2. **数据**：新增配置已入数据表 / 数据资产，未硬编码玩家可见文本
3. **持久化**：新增状态已按第 11 节接入 `AutoSave`
4. **UI**：委托成对绑定 / 解绑；输入模式已恢复
5. **联机**：第 12 节预留点未被破坏
6. **构建**：UBT 编译通过，无新增警告 / 错误
7. **验证**：给出可复现的 PIE 验证路径与预期结果
