# C++ 部分：清单与扩展指南

> 只讲 `Source/My_Awaking_Game` 里的代码。蓝图那部分见 `蓝图部分_清单与扩展指南.md`。

---

## 1. 目录结构

```
Source/My_Awaking_Game/
  Public/    ← 头文件（声明、可配参数、蓝图能调的接口）
  Private/   ← 实现（规则、算法）
```

规则：**参数放 `UPROPERTY` 让人在编辑器里改，规则放 `.cpp` 里写死**。这样以后加内容不用改代码。

---

## 2. 类清单

### 2.1 流程 / 数据（三个 GameInstance 子系统 + 纯类型）

| 文件 | 类 | 作用 | 改了会影响谁 |
|---|---|---|---|
| `MyFlowTypes.h` | `EMyFlowStage` | 流程阶段枚举（注册/体验/正式觉醒/任务中/学府） | `BP_MyGameInstance`、`Player_PC` 的 FlowGate |
| `MyAwakingGameInstance.h/.cpp` | `UMyAwakingGameInstance` | 全程唯一：阶段、玩家名、广播阶段变化 | 全局 |
| `MyProgressionTypes.h` | `FMyRealmDef` / `FMyLevelInfo` | 境界表行结构 / 等级快照 | `DT_Realm_Default`、所有等级 UI |
| `MyProgressionSubsystem.h/.cpp` | `UMyProgressionSubsystem` | 经验、升阶、称号、上限判断 | `W_LevelBar` / `W_ExpPopup` / `W_StatsPanel` |
| `MyQuestTypes.h` | `EMyQuestState` / `EMyQuestType` / `FMyQuestObjective` | 任务状态、目标类型、目标结构 | `DA_Quest_*`、任务 UI |
| `MyQuestDefinition.h` | `UMyQuestDefinition` | 任务资产（一个资产=一个任务） | 所有 `DA_Quest_*` |
| `MyQuestSubsystem.h/.cpp` | `UMyQuestSubsystem` | 接任务、算进度、限时、结算、给经验/称号 | `W_QuestTracker` / `W_QuestResult` / 触发 Actor |
| `MyInventoryTypes.h` | `FMyItemStack` | 背包格子数据 | 背包 UI |
| `MyItemDefinition.h` | `UMyItemDefinition` | 物品资产 | 所有 `DA_Item_*`、拾取物 |
| `MyInventorySubsystem.h/.cpp` | `UMyInventorySubsystem` | 加/删/查物品、广播变化 | 背包 UI、拾取物 |
| `MySaveGame.h` | `UMySaveGame` | 存档文件：玩家名/阶段/等级/称号/背包/任务/天赋职业/属性/位置 | 读档后的所有系统 |
| `MySaveSubsystem.h/.cpp` | `UMySaveSubsystem` | `SaveToSlot` / `LoadFromSlot` / `DoesSlotExist` / `DeleteSlot` | 存档按钮、读档按钮 |

### 2.2 角色 / GAS

| 文件 | 类 | 作用 |
|---|---|---|
| `MyPlayerBase.h/.cpp` | `AMyPlayerBase` | 玩家基类：GAS 组件、属性初始化、技能授予、受击表现、经验/背包转发、`OnAttributeChanged` |
| `PlayerAbilitySystemAttributeSet.h/.cpp` | `UPlayerAbilitySystemAttributeSet` | 属性集：`Health` `MaxHealth` `Mana` `MaxMana` `Attack` `Defense` `AttackSpeed` `Damage` |
| `MyPlayerAbilitySystemComponent.h/.cpp` | `UMyPlayerAbilitySystemComponent` | 技能系统组件（授予/激活/冷却） |
| `MyGameplayAbility.h/.cpp` | `UMyGameplayAbility` | 技能基类（24 KB，公共流程都在这） |
| `MyBasicAttackAbility.h/.cpp` | `UMyBasicAttackAbility` | 普攻 |
| `MySharedAttackAbility.h/.cpp` | `UMySharedAttackAbility` | 共用攻击逻辑 |
| `MyTalentAbility.h/.cpp` | `UMyTalentAbility` | 天赋技能基类 |
| `MyTalentAbilities.h/.cpp` | `UMyTalentAbility_Earth/Fire/Metal/Water/Wood/Omni` | 六系天赋 |
| `MyUltimateAbility.h/.cpp` | `UMyUltimateAbility` | 大招 |
| `ExecCalc_Damage.h/.cpp` | `UExecCalc_Damage` | 伤害公式（防御减免在这） |
| `MyGameplayTags.h/.cpp` | `MyGameplayTags` | 所有 GameplayTag 常量（改技能必须看它） |

### 2.3 Boss

| 文件 | 类 | 作用 |
|---|---|---|
| `MyBossCharacter.h/.cpp` | `AMyBossCharacter` | Boss 本体（33 KB）：阶段、技能调度、狂暴、死亡 |
| `BossGroundZone.h/.cpp` | `ABossGroundZone` | 地面持续伤害区域 |
| `MyBossMeleeAbility.h` | `UMyBossMeleeAbility` | 近战 |
| `MyBossSkillAbility.h` | `UMyBossSkillAbility` | 施法 |
| `MyBossStrikeAbility.h` | `UMyBossStrikeAbility` | 重击 |
| `MyBossSwampAbility.h/.cpp` | `UMyBossSwampAbility` | 沼泽 |
| `BTService_BossPhase.h/.cpp` | `UBTService_BossPhase` | 行为树服务：阶段判断 |
| `BTTask_BossMelee.h/.cpp` | `UBTTask_BossMelee` | 行为树任务：近战 |
| `BTTask_BossCastSkill.h/.cpp` | `UBTTask_BossCastSkill` | 行为树任务：施法 |

### 2.4 GameplayEffect（全是纯 C++ 类，数值在编辑器里配）

`GE_Damage`、`GE_InstantDeath`、`GE_Buff`、`GE_BuffIgnoreDefense`、`GE_Cooldown`、`GE_DamageOverTime`、`GE_DebuffAttackSpeed`、`GE_DebuffRoot`、`GE_DeathAura`、`GE_InitAttributes_FromGameInstance`、`GE_BossEnrage`、`GE_BossAuraHaste`、`GE_BossAuraAccel`、`GE_BossDoTPercent`

### 2.5 Actor

| 文件 | 类 | 作用 |
|---|---|---|
| `MyPickupActor.h/.cpp` | `AMyPickupActor` | 拾取物基类：碰撞 → 进背包 → 上报任务进度 |
| `MyQuestTriggerActor.h/.cpp` | `AMyQuestTriggerActor` | 任务触发器基类：碰撞 → `StartQuest` → 广播 `OnTriggered` |

> 注意：**拾取逻辑不在 `AMyPlayerBase` 里**。`AMyPlayerBase` 只做两件事：被 `AMyPickupActor` 的球体检测 `Cast` 到（确认"捡东西的是玩家"），以及把背包快照 `GetInventorySnapshot()` 转发给 UI。真正"碰到就进背包"的代码在 `AMyPickupActor::HandleBeginOverlap`。

> **`bRequireQuestActive` 默认是 `true`**：任务没接的时候碰到彼岸花，**不提示、不消失**——这是设计，不是 bug。
> 完整的拾取顺序是：球体重叠 → `Cast` 到玩家 → 任务没激活就 `return` → 物品定义为空就 `return` → 背包满就 `OnInventoryFull`（不消失）→ 入袋 + 上报任务进度 → `OnPickedUp`（表现）→ `bDestroyOnPickup` 才销毁。
> 所以**蓝图里不要再自己接一条 `ActorBeginOverlap`**，那条不走任务判断/背包/进度，会在"花没了但进度没涨"上翻车。

---

## 3. 关键接口速查

### 成长（`UMyProgressionSubsystem`）

| 接口 | 用途 |
|---|---|
| `AddExperience(int32)` | **唯一加经验入口**。≤0 直接返回；返回实际加了多少 |
| `GetLevelInfo()` | 等级快照（境界名/阶名/当前经验/还差多少/进度 0~1） |
| `IsMaxLevel()` | 是否到顶（到顶后加经验只涨总经验） |
| `UnlockTitle(FName)` / `HasTitle` / `GetTitles()` | 称号 |
| `ResetProgression()` | 重开流程清空 |
| `Config`（`UDataTable*`） | 挂 `DT_Realm_Default`，留空则用内置兜底（100 起、每阶 +50） |
| 委托 `OnLevelChanged` / `OnExpGained` / `OnTitleUnlocked` | UI 绑这三个 |

**两个必须知道的细节（这两条是本项目实际踩过的坑）**

1. **`Config` 不能放 `GameInstance` 的 `Event Init` 里设。**
   那一刻 `Get Game Instance Subsystem` 会返回 `None`（WorldContext 还没准备好），日志会出现：
   ```
   无访问 正在尝试读取属性 CallFunc_GetGameInstanceSubsystem_ReturnValue
   无访问 正在尝试在一个对象上指定变量
   ```
   表现就是等级一直显示"境界 1"、升阶需求走兜底 350。正确时机是**玩家 `BeginPlay`**（蓝图 `Player_PC` 里 `SET Config`）。

2. **两个委托的触发次数不一样：**

   | 委托 | 什么时候广播 |
   |---|---|
   | `OnLevelChanged` | **只有真的升阶/升境界时才广播** |
   | `OnExpGained` | **每次加经验都广播**（没升级也广播） |

   所以"经验条要跟着经验走"必须绑 `OnExpGained`；只绑 `OnLevelChanged` 就会出现"加了经验条不动、升级才跳一下"。

### 任务（`UMyQuestSubsystem`）

| 接口 | 用途 |
|---|---|
| `StartQuest(UMyQuestDefinition*)` | 接任务（已有任务/做过的不给接） |
| `ReportProgress(FName TargetId, int32 Delta)` | 上报进度（拾取/击杀/到达都走它） |
| `CompleteQuest(bool bSuccess)` | 结算：成功给经验+解锁称号+回收物品；失败只给失败经验 |
| `CheckTimeout()` | 超时判定，**由 `W_QuestTracker` 每 Tick 调** |
| `GetActiveQuest()` / `GetLastFinishedQuest()` / `GetQuestState()` / `GetLastResult()` | UI 读数据 |
| `GetObjectiveProgress(...)` / `GetRemainingSeconds()` | 追踪面板显示 |
| 委托 `OnQuestChanged` / `OnQuestFinished(EMyQuestState)` | UI 绑这两个 |

### 背包（`UMyInventorySubsystem`）

`AddItem` / `RemoveItem` / `GetItemCount` / `GetSnapshot`（完整背包）/ `MaxSlots=25`（满了返回 0） / 委托 `OnInventoryChanged`。
存档相关：`GetSlots()`（连空格一起拿走）/ `RestoreSlots(TArray<FMyItemStack>)`（按原格子位置还原）。

### 存档（`UMySaveSubsystem`）

| 接口 | 用途 |
|---|---|
| `SaveToSlot(FString SlotName)` | 把当前世界打包写盘；返回 false = 失败（槽名为空 / 没权限） |
| `LoadFromSlot(FString SlotName)` | 读盘并回填各子系统；**不负责换图** |
| `GetLoadedLevelName()` | 读档后拿到存档所在关卡，蓝图接着 `OpenLevel` |
| `HasLoadedPlayerTransform()` | 存档里有没有玩家坐标 |
| `DoesSlotExist(FString)` / `DeleteSlot(FString)` | 判断/删除存档槽 |

存档文件本体是 `UMySaveGame`（`MySaveGame.h`），字段一览：玩家名、`FlowStage`、境界/阶/当前经验/总经验、称号、天赋技能类、职业通用攻击技能类、生命/蓝量上限、攻击、防御、当前血/蓝、关卡名、坐标、朝向、背包 25 格、任务快照 `FMyQuestSaveState`。

### 玩家（`AMyPlayerBase`）

属性读写、`GetAbilitySystemComponent`、受击表现、`AddExperience` 转发、`GetLevelInfo` 转发、`GetInventorySnapshot` 转发、`OnLevelChanged` 转发、`OnAttributeChanged`、Flow 相关事件。

---

## 4. 常见扩展怎么做

### 4.1 加一个新属性

1. `PlayerAbilitySystemAttributeSet.h`：加

```cpp
UPROPERTY(BlueprintReadOnly, Category = "Attributes")
FGameplayAttributeData CritRate;
ATTRIBUTE_ACCESSORS(UPlayerAbilitySystemAttributeSet, CritRate);
```
2. `PlayerAbilitySystemAttributeSet.cpp` 的 `GetLifetimeReplicatedProps` / 初始化里补上
3. `GE_InitAttributes_FromGameInstance.cpp` 里给初值（它从 GameInstance 读职业数值）
4. **关编辑器完整编译再重启**（新增反射字段必须重启）
5. 蓝图侧：属性面板/属性变化提示里加一行，读 `GetCritRate`

### 4.2 加一个新技能

1. 继承 `UMyGameplayAbility` 新建一个类（例如 `UMyAbility_IceSpike`）
2. 在 `MyPlayerBase` 的 `DefaultAbilities`（`EditDefaultsOnly` 数组）里加一项授予
3. 配一个 `GE_Damage` 资产给它用
4. 蓝图侧：`W_SkillBar` 加一格图标，绑对应冷却标签
5. GameplayTag 在 `MyGameplayTags.h` 里统一加，别在蓝图里手打字符串

### 4.3 加一个新 GameplayEffect

1. 复制最接近的 `GE_*` 类（例如 `GE_Buff`）改类名
2. 改 `GE_*.cpp` 里的 `DurationPolicy` / 修饰的属性 / 标签
3. 在编辑器里新建该类的 GE 蓝图资产，配数值
4. **同样必须完整编译重启**

### 4.4 加一种新任务类型（例如"对话"完成）

1. `MyQuestTypes.h` 的 `EMyQuestType` 加一项（要重启）
2. `UMyQuestSubsystem` 里 `ReportProgress` 的匹配逻辑不用改（它只比 `TargetId`），进度推进由**调用方**决定：
   - 收集 → 拾取物上报
   - 击杀 → 敌人死亡时 `ReportProgress(EnemyId)`
   - 到达 → 触发器 `ReportProgress(LevelName)`
   - 对话 → NPC 对话结束时报
3. 蓝图侧不用改（追踪面板按 `Objectives` 通用显示）

### 4.5 改经验曲线 / 公式

- **只改数值**：动 `DT_Realm_Default`（`StageBaseExp`、`StageExpStep`、`StageCount`、`RealmIndex`），不碰代码
- **改算法**：动 `MyProgressionSubsystem.cpp` 的 `AddExperience` / `GetRequiredExp`。**所有加经验都走 `AddExperience`**，改这一处全局生效

### 4.6 加一个新流程阶段

1. `MyFlowTypes.h` 的 `EMyFlowStage` 加一项（显示名写中文）
2. 关编辑器 → 完整编译 → 重启（`UENUM` 新增项属于反射类型，Live Coding 不认）
3. 蓝图 `Player_PC` 的 `FlowGate_ApplyStage` Switch 里就会出现新 case
4. 所有 `SetFlowStage` 的地方检查一遍要不要覆盖新阶段

### 4.7 加一个新的全局系统（例如成就）

照着现有的三个子系统抄：

1. `UMyXxxSubsystem : public UGameInstanceSubsystem`（全程活着，换关卡不丢）
2. 数据字段放 `private`，对外只给 `UFUNCTION(BlueprintCallable/BlueprintPure)`
3. 变化用 `DECLARE_DYNAMIC_MULTICAST_DELEGATE` + `UPROPERTY(BlueprintAssignable)` 广播
4. 需要跨关卡存的东西，**不要放 Actor 上，放子系统**
5. 同样要完整编译重启

> 如果只是"某个关卡内的东西"（比如陷阱、门），用 `UWorldSubsystem` 或直接 Actor + 蓝图，别放 GameInstance。

### 4.8 给存档加一个新字段

分两种情况，别抄错：

**A. 数据本来就挂在某个子系统上**（等级 / 背包 / 任务）

1. 子系统里加 `CaptureSaveState()` / `RestoreSaveState()`（或 `GetSlots()` / `RestoreSlots()`）
2. `MySaveGame.h` 加对应字段
3. `MySaveSubsystem::BuildSaveObject()` 里存，`LoadFromSlot()` 里还
4. 蓝图不用改，因为存档入口永远是 `SaveToSlot` / `LoadFromSlot`

**B. 新数据是"全局一个变量"**（比如设置项、已解锁的地图）

1. 字段直接放 `UMyAwakingGameInstance`
2. `MySaveGame.h` 加字段 → `BuildSaveObject` 填 → `LoadFromSlot` 写回
3. 读档后如果需要 UI 刷新，在 `LoadFromSlot` 末尾补一次广播

**注意**：

- 新增字段后，**老存档读出来该字段是默认值**。想兼容就在 `SaveVersion` 上加版本号，在 `LoadFromSlot` 里判断。
- 新增 `UPROPERTY` 必须**关编辑器完整编译再重启**。
- 如果字段是资产引用（技能类 / 物品定义），用 `TSubclassOf` / `TObjectPtr` 存即可，SaveGame 会自动存"资产路径"，读档时再加载。

---

## 5. 编译注意事项（很重要）

| 情况 | 要做什么 |
|---|---|
| 新增/删除 `UCLASS`、`USTRUCT`、`UENUM`、`UPROPERTY`、`UFUNCTION` | **关掉编辑器 → 完整编译 → 重启编辑器**。Live Coding 只认函数体，不认新反射类型 |
| 只改 `.cpp` 里的函数体 | Live Coding 可以，但改完要重启 PIE |
| 改了头文件里的 UPROPERTY 默认值 | 已在磁盘上的蓝图资产**不会自动跟着变**，需要打开资产重新保存 |
| 编译报"找不到类型" | 先确认模块名（`My_Awaking_Game`）和 `_API` 宏 |

### 5.1 日志里最常见的两句告警（中文版 UE 显示"无访问"）

| 日志 | 意思 | 典型原因 |
|---|---|---|
| `无访问 正在尝试读取属性 XXX` | 某个引脚拿到的对象是 `None` | `Get Game Instance Subsystem` 太早调；`Cast` 失败；控件变量没绑上 |
| `无访问 正在尝试在一个对象上指定变量` | `SET 变量` 的目标是 `None` | 同上；常见于 `GameInstance.Event Init` 里往子系统写值 |

排查口诀：**先看告警出现在哪个蓝图的哪个函数**（日志里会带 `ExecuteUbergraph_XXX` 和字节码偏移），再看那个函数里第一个"有对象输入"的节点。日志路径：`Saved/Logs/My_Awaking_Game.log`。

`InputMode:UIOnly - Attempting to focus Non-Focusable widget` 不算错误但会丢键盘焦点：把 `In Widget to Focus` 留空，或给目标控件勾 `Is Focusable`。

---

## 6. 改动风险表

| 文件 | 风险 | 说明 |
|---|---|---|
| `MyProgressionSubsystem.cpp` | 中 | 所有经验都走这，改错全部 UI 跟着错 |
| `MyQuestSubsystem.cpp` | 中 | 结算里同时做了给经验、解锁称号、回收物品，改时注意别漏 |
| `MyGameplayAbility.cpp`（24 KB） | **高** | 技能公共流程，所有技能都继承 |
| `MyBossCharacter.cpp`（33 KB） | **高** | Boss 全部行为 |
| `ExecCalc_Damage.cpp` | **高** | 伤害公式，改完所有数值都会变 |
| `MyPlayerBase.cpp`（20 KB） | 中 | 输入/技能授予/属性初始化都在这 |
| `MySaveSubsystem.cpp` | 中 | 光这里读/写各子系统；改字段顺序会让老存档错位，加字段记得上 `SaveVersion` |
| `MyPlayerAbilitySystemAttributeSet` | 低 | 只加字段，不动已有 |
| `MyQuestDefinition.h` / `MyItemDefinition.h` | 低 | 纯数据字段，加字段最安全 |

**建议**：改高风险的四个文件前，先复制一份到 `Source/_Backup_日期/`（跟项目里已有的备份习惯一致）。
