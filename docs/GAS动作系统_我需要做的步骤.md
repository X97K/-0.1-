# GAS 动作系统 —— 你需要做的步骤（清单版）

> 这份文档只讲**你需要手动做的事**。
> C++ 侧（技能框架）我已经写完并编译通过了，那部分你不需要在编辑器里做任何事。

---

## 0. 先对一下账：现在已经有什么

### C++ 侧（已完成，编译通过，不需要你动手）

| 类 | 作用 |
|---|---|
| `MyGameplayAbility` | 所有技能的父类：统一流程 激活→冷却→播动画→延迟→结算→结束 |
| `MyBasicAttackAbility` | 普攻 |
| `MySharedAttackAbility` | 通用攻击技能（横扫） |
| `MyTalentAbility` | 天赋技能父类 |
| `MyTalentAbility_Earth / _Fire / _Metal / _Water / _Wood / _Omni` | 6 个元素天赋，只有数字不同 |
| `MyUltimateAbility` | 大招：半血以下斩杀全场 + 队友伤害开关 |
| `GE_Damage` + `ExecCalc_Damage` | 伤害容器 + 伤害公式 `max(1, 攻击×倍率 − 防御)` |
| `GE_Cooldown` | 冷却（一条 GE 服务所有技能，时长运行时传） |
| `MyBossCharacter` | Boss 的 C++ 基类：原生 ASC + 属性初始化 + 两个技能 + 狂暴 + 死亡气息倒计时 + 死亡处理 |
| `MyBossMeleeAbility` / `MyBossSkillAbility` | Boss 的两个招式（近战普攻 / 范围技能），只有数字不同 |
| `GE_BossEnrage` | 狂暴：把 `AttackSpeed` 乘 2（技能基类拿它去缩放蒙太奇播放速度和命中延迟） |
| `GE_DeathAura` / `GE_InstantDeath` | 死亡气息（每 10 秒掉 1% 最大生命）/ 到点致死（血 Override 成 0） |
| `BTService_BossPhase` / `BTTask_BossMelee` / `BTTask_BossCastSkill` | 行为树节点：阶段检测 / 近战普攻 / 放技能 |

**关键点：这些技能类的动画、特效槽位现在都是空的，代码是"有就播、没有就跳过"。所以在你放资源之前，它们照样能算伤害、进冷却。**

### 编辑器侧（还没做，就是下面这些步骤）

---

## 1. 第一步：关编辑器 → 整编 → 重开（**必做**）

**为什么要**：新增了 C++ 类，必须整编一次，否则编辑器里搜不到这些类。

**注意**：必须先**完全关掉编辑器**。编辑器开着的时候会占一个叫 `LiveCoding` 的全局互斥体，UBT 会直接拒绝编译并报 `Unable to build while Live Coding is active`，而且 Live Coding **不能新增 C++ 类**。

- [ ] 关闭虚幻编辑器（任务管理器里确认 `UnrealEditor.exe` 已经没了）
- [ ] 用下面这条命令整编编辑器目标，或者直接在 Rider / Visual Studio 里编译 `My_Awaking_GameEditor` 的 Development 配置

```powershell
& 'C:\Program Files\Epic Games\UE_5.3\Engine\Build\BatchFiles\Build.bat' My_Awaking_GameEditor Win64 Development -Project='c:\UE_Projects\My_Awaking_Game\My_Awaking_Game.uproject' -WaitMutex -FromMsBuild -Log='c:\UE_Projects\My_Awaking_Game\Saved\Logs\ubt_build_editor.txt'
```

- [ ] 编译成功后重新打开工程
- [ ] **验收**：在蓝图编辑器里随便找个 `TSubclassOf<MyGameplayAbility>` 的槽，点开类选择器搜 `MyBasicAttackAbility`，**能搜到**就说明这一步成了

---

## 2. 第二步：给 `BP_PlayerBase` 接线

打开 `BP_PlayerBase` → 工具栏 **Class Defaults**（类默认值）。

### 2.1 填 4 个输入资产（左侧分类 `Input`）

| 字段 | 填哪个资产 | 备注 |
|---|---|---|
| `Basic Attack Action` | `IA_BasicAttack` | 在 `Content/BP_Player/增强输入/` |
| `Shared Skill Action` | `IA_Skill01` | 通用技能（按你原来的设计） |
| `Talent Skill Action` | `IA_Skill02` | 天赋技能（按你原来的设计） |
| `Ultimate Action` | `IA_Ultimate` | 大招 |

> 这两个技能具体哪个配 `Skill01` 哪个配 `Skill02`，按你原来的设计来；不确定就先都指上、进游戏按一下看哪个技能触发，再换回来。
> 前提：这 4 个 IA **已经在你的输入映射上下文（IMC）里绑好了键**——原来蓝图能触发，就说明已经绑好了，不用动。

### 2.2 填 3 个技能类（左侧分类 `GAS|Abilities`）

| 字段 | 填哪个类 |
|---|---|
| `Basic Attack Ability Class` | `MyBasicAttackAbility` |
| `Shared Attack Ability Class` | `MySharedAttackAbility` |
| `Ultimate Ability Class` | `MyUltimateAbility` |

> 天赋技能**不在这里填**。天赋是觉醒/选职业流程跑完之后，调 `GrantTalentAbility` 动态授予的（见第 5 步）。

### 2.3 删掉蓝图里旧的输入节点

- [ ] 在事件图表里找 `Bind Action` 节点（绑定 `IA_BasicAttack` / `IA_Skill01` / `IA_Skill02` / `IA_Ultimate` 的那几个）→ **删掉**
- [ ] 找直接 `Play Montage`（直接播攻击动画）的那串逻辑 → **删掉**
- [ ] **不要**在蓝图里手动再加 `AbilitySystemComponent` / `AttributeSet` 组件——C++ 构造函数里已经建好了，再加一份会变成两套，出问题

- [ ] **验收**：编译蓝图，没有报错；`Setup Player Input Component` 不需要你写

---

## 3. 第三步：Boss 的 GAS（C++ 侧已做完，你要做的是"指资产 + 搭行为树"）

### 3.1 已经做完的（不用你动手）

`AMyBossCharacter` 现在是个完整的 C++ Boss 基类，和玩家一个思路：**逻辑在 C++，蓝图只指资产**。

| 做了啥 | 说明 |
|---|---|
| 原生 `UAbilitySystemComponent` | 挂在 Boss 自己身上。**为什么不用玩家那个子类**：玩家子类提供的是「按输入标签授予/激活技能」，那是给按键用的；Boss 的招式由行为树按句柄直接激活，没有"输入槽"这个概念 |
| 实现 `IAbilitySystemInterface` | 技能索敌（`GetAbilitySystemComponent`）能找到它，所以打得动 |
| 属性初始化 | 复用 `GE_InitAttributes_FromGameInstance`（那个 GE 本来就是通用的），数值 `MaxHealth 100 / Health 100 / Attack 12 / Defense 1`，默认值写在构造函数里，Class Defaults 里随时能改。顺序仍是**先上限、后当前值** |
| 授予两个技能 | `MyBossMeleeAbility`（近战普攻，半径 250、冷却 1.5 秒）、`MyBossSkillAbility`（范围技能，半径 900、倍率 2.0、冷却极短），句柄存下来给行为树用 |
| 狂暴 | 血量 ≤ 50%（`EnrageHealthPercent`，可改）自动挂 `GE_BossEnrage` → `AttackSpeed` ×2，并挂上 `State.Boss.Enraged`；**狂暴期间技能跳过冷却**，一直持续到死。狂暴时技能基类会拿 `AttackSpeed` 把**蒙太奇播放速度**和**命中结算延迟**一起按倍率缩放，等于攻速双倍 |
| 死亡气息 | 开局立刻挂到玩家身上：`GE_DeathAura`（每 10 秒掉 1% `MaxHealth`，一直挂着）+ 一个 **C++ 定时器**，180 秒到点施加 `GE_InstantDeath`（把当前血 Override 成 0）。**没用 GE 的"周期=时长"那套**，两件事分开写更清楚 |
| 死亡处理 | HP ≤ 0 → 往黑板写 `bIsDead = true` + 停掉行为树逻辑（双保险）+ 撤掉玩家身上的气息和倒计时 + 触发蓝图死亡表现 |
| AI 启动 | C++ 构造函数里就把 `AIController Class`（引擎自带 `AAIController`）和 `Auto Possess AI = Placed in World or Spawned` 配好了；`BeginPlay` 最后一句调 `RunBehaviorTree(BehaviorTreeAsset)`。**所以不用再建一个 AIController 蓝图资产**，你只要在 `BP_Boss` 里把 `Behavior Tree Asset` 指到 `BT_Boss` |

玩家那边也补了一行：`AMyPlayerBase::BeginPlay` 给自己挂 `State.Team.Ally` **松散标签**（松散 = 不占效果槽、不会被驱散）。
技能索敌靠它区分敌我：带这个标签的算自己人，没这个标签又持有 ASC 的一律当敌人（Boss 就是这一类）。

> ⚠️ **正因为玩家现在算"自己人"**，Boss 那两个技能里都把 `bCanHitAllies` 打开了，否则 Boss 会打不到玩家。以后加"友方 NPC"要注意同一件事。

### 3.2 你要做的 A：指资产（`BP_Boss` 的 Class Defaults）

**构造函数里已经默认指向 C++ 类了，所以「没换过 = 什么都不用填」——只有一个例外：`Behavior Tree Asset` 必须你来指。**

| 字段 | 默认值 | 备注 |
|---|---|---|
| `Behavior Tree Asset` | 空 | **必须填** → 指到 `BT_Boss`。不填就不跑行为树（属性/狂暴/死亡气息照样跑，只是 Boss 不放招） |
| `Melee Ability Class` | `MyBossMeleeAbility` | 想加动画就做薄壳蓝图再指过来（做法见第 7 节） |
| `Skill Ability Class` | `MyBossSkillAbility` | 同上 |
| `Enrage Effect Class` | `GE_BossEnrage` | 一般不动 |
| `Death Aura Effect Class` | `GE_DeathAura` | 一般不动 |
| `Instant Death Effect Class` | `GE_InstantDeath` | 一般不动 |

可以随手改的数值：

- `Boss|Attributes` → `Max Health Value 100` / `Attack Value 12` / `Defense Value 1`
- `Boss|Enrage` → `Enrage Health Percent`（默认 `0.5`，想三分之一血狂暴就填 `0.33`）
- `Boss|DeathAura` → `Death Aura Timeout`（默认 `180`）

### 3.3 你要做的 B：搭行为树（这才是大头，资产由你搭）

C++ 侧的**节点类**都写好了，**资产（BT / BB）由你搭**——因为距离阈值、走位、朝向这类"手感"参数放资产里，以后调起来不用重编译。

**① 黑板 `BB_Boss`，就这四把钥匙（多一把都不用）：**

| 键名 | 类型 | 谁写 | 谁读 |
|---|---|---|---|
| `BossPhase` | Int | `BTService_BossPhase`（C++） | 行为树分支（0 = 常规，1 = 狂暴） |
| `bIsDead` | Bool | `AMyBossCharacter::HandleDeath`（C++） | 你的 Decorator：`bIsDead == false` 才继续，等于"中止全树" |
| `TargetActor` | Object → Actor | `BTService_BossPhase`（C++，自动锁 0 号玩家） | Task / MoveTo 取目标 |
| `DistanceToTarget` | Float | `BTService_BossPhase`（C++，每 0.25 秒刷一次距离） | 你的距离 Decorator：`DistanceToTarget <= 250` |

> ✅ **寻敌和测距 C++ 已经替你做了**（就在 `BTService_BossPhase` 里，它每 0.25 秒刷一次），
> 所以你不用自己写"找玩家"的节点，也不用给关卡装 NavMesh。

**② 行为树 `BT_Boss`，可以直接照这个骨架搭（近 → 中 两段够用）：**

```
BT_Boss
└─ Selector
   └─ Sequence
      ├─ Service: BTService_BossPhase          ← 每 0.25 秒刷 阶段号 / 玩家 / 距离；到半血顺带挂狂暴
      ├─ Decorator: bIsDead == false           ← 你自己加；死了全树停
      └─ Selector
         ├─ Sequence                           ← 近距离：普攻
         │  ├─ Decorator: DistanceToTarget <= 250
         │  └─ Task: BTTask_BossMelee
         └─ Task: BTTask_BossCastSkill         ← 中距离：范围技能（半径 900，站远也能打到）
```

> 阈值 250 / 900 是为了跟技能半径对上；想改手感，改的是**资产里的数字**，不是代码。
> 想让 Boss 主动贴近玩家，在近距离那个 Sequence 里再加个引擎自带的 `MoveTo` 节点即可（那个才需要 NavMesh）。

**③ 新建 BT / BB 时用哪个类（都已就位）：**

| 类 | 类型 | 干嘛 |
|---|---|---|
| `BTService_BossPhase` | Service | 检测血量阶段 → 写 `BossPhase`；顺带喊一声 `ApplyEnrage()`（重复喊无副作用） |
| `BTTask_BossMelee` | Task | 薄壳：喊 Boss `ActivateMeleeAbility()`，放不出来（冷却 / 正在放别的招 / 已死）返回 Failed |
| `BTTask_BossCastSkill` | Task | 薄壳：喊 Boss `ActivateSkillAbility()`，同上 |

Boss 暴露给行为树的接口（BT 里也能直接调）：
`ActivateMeleeAbility()` / `ActivateSkillAbility()` / `ApplyEnrage()` / `IsEnraged()` / `GetHealthPercent()` / `IsDead()`

**④ AI 控制器不用你建了（C++ 已经配好）：**

- [x] `AIController Class` = 引擎自带 `AAIController`、`Auto Possess AI` = `Placed in World or Spawned` —— 都写在 `AMyBossCharacter` 构造函数里
- [x] 行为树由 `BeginPlay` 里 C++ 直接 `RunBehaviorTree(BT_Boss)` 启动（放在最后，属性都灌好了才跑，不会误判残血）
- [x] 黑板不用手动挂：在 `BT_Boss` 资产顶部的 `Blackboard Asset` 字段指一下 `BB_Boss`，`RunBehaviorTree` 会自动把它设给控制器
- [ ] 你只要做一件事：`BP_Boss` 的 Class Defaults → `Boss|AI` → `Behavior Tree Asset` 指到 `BT_Boss`

> ⚠️ **键名必须逐字对上 C++**，否则死了行为树不会停：
> - 死亡键在 C++ 里写死是 **`bIsDead`**（`AMyBossCharacter::BlackboardDeadKeyName`），
>   如果你 BT 里的装饰器写的是 `IsDead`（少个 b），Boss 死了行为树不会中止 —— 要么改 BT，要么改 `BlackboardDeadKeyName`，二选一，别两边不一致。

**⑤ 验收**：PIE 里

| # | 期望 |
|---|---|
| 1 | 打 Boss 时它的血会掉（说明 ASC 通了） |
| 2 | 开局玩家身上就有死亡气息，每 10 秒掉一次血（掉的是**玩家的血**） |
| 3 | 玩家把 Boss 打到 50% 以下 → 自动狂暴（技能不再进冷却、动画（有的话）变快） |
| 4 | 把 Boss 打死 → 玩家的死亡气息消失，180 秒倒计时也停了（不会陪着死） |
| 5 | 不打死 Boss、硬撑 180 秒 → 玩家直接死 |

> 单机调试诀窍：想快点看到第 5 条，把 `Death Aura Timeout` 临时改成 `10`，
> 或者把 `Max Health Value` 调到 `5` 让 Boss 很快死。

---

## 4. 第四步：清理作废的资产

因为 GAS 逻辑已经整体搬到 C++，这些旧的**空蓝图**（里面的 Modifier / 逻辑都是空的）已经没用了：

- [ ] `Content/GAS/` 下的这些，全部删掉：
  - `GA_BasicAttack`
  - `GA_SharedAttackt`（注意这个拼写多了一个 `t`）
  - `GA_Ultimate`
  - `GA_Talent_Earth` / `GA_Talent_Fire` / `GA_Talent_Metal` / `GA_Talent_Omni` / `GA_Talent_Water` / `GA_Talent_Wood`
  - `GE_Damage`、`GE_UltimateExecute`、`GE_Cooldown_*`

**别急着删的**：

- ⚠️ `Content/GAS/Data/DT_TalentAbility` —— 这是**数据表**，觉醒/选职业流程可能还在读它。**先留着**，等你确认流程不用它了再删。

> 删之前建议先备份一份（把 `Content/GAS` 整个文件夹复制到工程外），万一有引用可以回头找。

---

## 5. 第五步：补上"授予天赋技能"这一步（这一步旧工程里从来没有）

### 先澄清：`BP_PlayerBase` 里的 `CalcFinalAttributes` **跟这一步无关**

那个函数只做一件事——**读数据、算数字**：把 `ST_Talent` 拆开，按 `E_ElementType` 走分支，输出 `Final HP / MP / Atk / Def`。
整张图里**一个技能类都没有**。**属性这块不用动，保持原样。**

### 再说现状：旧工程里根本没人授予过技能

我把整个 `Content` 目录搜了一遍：

| 搜索项 | 结果 |
|---|---|
| 引用 `GameplayAbility` 类的资产 | **0 个** |
| 引用 `GA_BasicAttack` 的资产 | **0 个** |

→ 那些 `GA_Talent_*` 蓝图是「建了但从没接线」的空壳。所以这一步不是"改已有节点"，而是**补一个从来没有的步骤**。

### 为什么不能在选天赋的地方直接授予

觉醒在 `AwakingMap`，选完职业后 `W_PlayerClass` 用 `OpenLevel` 进战斗地图（`WarriorMap` / `MageMap` / `BeasTamerMap` …）。
**选天赋的那一刻玩家角色还没生成，没有 ASC 可以授予技能。**

### 正确接法（推荐）：跟属性数值一个套路——存 GameInstance，玩家生成时授予

- [x] **（已做完）** 给 GameInstance 加了 `SelectedTalentAbilityClass` 字段（类型 `TSubclassOf<UMyGameplayAbility>`）——存在 GameInstance 上，切关卡不会丢（觉醒图 → 战斗图这一趟没问题）
- [x] **（已做完）** `AMyPlayerBase::BeginPlay` 里已经在授完三个固定技能后，自动读 GameInstance 里的这个字段去授予天赋技能
- [ ] **（你在编辑器里做，只有这一个节点）** 在**觉醒流程末尾**——也就是 `CalcFinalAttributes` 算完、`Set FinalHP / FinalMP / FinalAttack / FinalDefense` 那一串**旁边**——加一个 `Set Selected Talent Ability Class` 节点，按 `E_ElementType` 分支填：

> **注意：这个 Set 节点是加在 `BP_MyGameInstance` 上（就是图上"Set FinalHP…"那一片的地方），不是加在 `BP_PlayerBase` 上。**
> 原因见下面"为什么不放人物身上"。

| 天赋 | 填哪个 C++ 类 |
|---|---|
| 土 | `MyTalentAbility_Earth` |
| 火 | `MyTalentAbility_Fire` |
| 金 | `MyTalentAbility_Metal` |
| 水 | `MyTalentAbility_Water` |
| 木 | `MyTalentAbility_Wood` |
| 全能 | `MyTalentAbility_Omni` |

- [ ] **验收**：选完职业进入战斗地图后，按天赋技能键能触发（哪怕没动画，也要能掉血 / 进冷却）

> `GrantTalentAbility` 里已经做了"先回收旧天赋再授予新天赋"，反复换天赋不会出现"按一次键触发两个技能"。
>
> **为什么不干脆放在 `BP_PlayerBase`（"人物身上"）？**
> ① 天赋是**运行时随机抽**的，`BP_PlayerBase` 的 Class Defaults 是**编译期固定值**，表达不了"这次抽到火、下次抽到水"。
> ② `BP_PlayerBase` 只在战斗地图里出生，而"抽天赋"发生在 `AwakingMap`——那时候人物还没生成，没法往他身上写。
> ③ 伤害数值**不需要绑在人物身上**：倍率、冷却、半径、范围这些都已经写在技能类里了（`MyTalentAbilities.cpp`），人物只需要知道"授予哪个技能类"这一个信息，而这个信息只能从 GameInstance 拿。
>
> 另一种更省事的做法：我在 C++ 里做一个"按元素编号 → 天赋类"的映射表，蓝图只要 Set 一个 **int32 / FName**（C++ 读得了的类型），就不用连 6 条分支了。要不要换成这种，说一声。
>
> **一个还没堵的口子（读档）**：`BP_SaveGame` 里存的是 `AwakenedTalent`（`ST_Talent`），**没有**存这个技能类。所以"关掉游戏 → 重新打开 → 直接读档进战斗图"这种情况，GameInstance 是新的、这个字段是空的，天赋技能不会被授予。
> 两个修法，二选一：
> - **蓝图侧**：读档流程里，从存档的 `AwakenedTalent` 再走一遍"元素 → 技能类"的分支，然后 Set 一次（复用你马上要加的那个分支逻辑）
> - **C++ 侧**：我加一个 `BlueprintCallable` 的接口，你读档时只要把元素编号（int32）或天赋类传进来，C++ 自己映射 + 授予。这个更省事，推荐。

---

## 6. 第六步：验收测试清单

启动 PIE（在游戏里跑），逐条对：

| # | 操作 | 期望结果 |
|---|---|---|
| 1 | 按**普攻**键 | 最近的敌人在 200 范围内掉血，数值 = `max(1, 你的攻击力×1.0 − 目标防御)` |
| 2 | 0.8 秒内**连按普攻** | 第二次不生效（冷却生效） |
| 3 | 按**通用技能**键 | 半径 300 内**所有**敌人一起掉血，倍率 1.5 |
| 4 | 按**大招**键 | 半径 1500 内、血量 ≤ 上限 50% 的敌人**直接归零**；高于 50% 的按 2.0 倍率吃伤害 |
| 5 | 看血条（UMG） | 掉血时血条跟着动（走的是 `OnAttributeChanged` 广播，不用每帧轮询） |
| 6 | 正常移动/跳跃/视角 | 不受影响（旧的输入绑定没被破坏） |

### 没反应的时候按这个顺序排查

1. **按键完全没反应** → ① `BP_PlayerBase` 的 4 个 IA 是不是没填；② 这 4 个 IA 是不是不在当前 IMC 里；③ 蓝图里旧的 `Bind Action` 是不是还留着（两套绑定会打架）
2. **技能触发了但目标不掉血** → 目标身上没有 ASC（看第 3 步）
3. **数值是 0 或怪值** → 目标/自己的属性没初始化成功。检查 `BP_MyGameInstance` 的 `FinalHP/FinalAttack/FinalDefense` 有没有值，以及是不是跑完觉醒流程才进的关卡
4. **伤害一直是 1** → 说明防御力比"攻击×倍率"还高（公式下限是 1）。去 `ExecCalc_Damage.cpp` 调公式，或者检查属性值
5. **类选择器搜不到新类** → 第 1 步的整编+重开没做

---

## 7. 以后放动画 / 特效 / 蒙太奇时怎么做（不用改代码）

### 加法一：薄壳蓝图（推荐，随时能换资源）

1. 新建蓝图，父类选对应的 C++ 技能类（比如 `MyBasicAttackAbility`）→ 存成 `BP_GA_BasicAttack`
2. 打开它 → Class Defaults：
   - `Montage` → 拖入攻击动画
   - `Hit Cue Tag` → 填 `GameplayCue.Combat.Hit`（配合 GameplayCueNotify 资产出特效/音效）
3. 回到 `BP_PlayerBase`，把 `Basic Attack Ability Class` 换成这个蓝图

**好处：不动一行 C++、不用重编译，随时换资源。**

### 加法二：调 `Hit Delay` 对齐命中帧

现在没动画，`Hit Delay = 0`（按下立刻结算）。等有了挥砍动画，把它调成"刀砍到人的那一帧"的时间（比如 `0.35`），手感就对了。

这个参数每个技能类里都有，在 Class Defaults 里能直接改。

### 加法三：想改成"靠动画事件触发伤害"

现在是**靠 `Hit Delay` 计时**触发结算的（这样没动画也能跑）。
如果你以后想更精确——在蒙太奇里加个 `AnimNotify`，打到哪一帧就在哪一帧结算——告诉我，我把 `Hit Delay` 换成监听动画事件（标签和事件接口都已经预留好了：`Event.Combat.Hit` / `Event.Ultimate.Slash`）。

---

## 8. 老坑提醒（都是你之前踩过的）

| 坑 | 现象 | 怎么办 |
|---|---|---|
| Live Coding 占互斥体 | `Unable to build while Live Coding is active` | 关掉编辑器再整编；Live Coding 不能新增 C++ 类 |
| 新增类搜不到 | 类选择器里没有新类 | 整编 **Editor** 目标 + 重开编辑器 |
| 属性初始化灌成 0 | 血量/攻击全是 0 | 初始化 GE 里必须是**先上限、再当前值**（已经修好了，别改回去） |
| 文件编码 | `C2001 / C4819`，中文注释乱码 | `Source` 下 `.h/.cpp/.cs` 必须是 **UTF-8 with BOM** |
| GameplayCue 不触发 | 没特效没声音 | ① 标签必须以 `GameplayCue.` 开头（我们的已经是）；② 得有对应的 GameplayCueNotify 资产 |
| 键位改了不生效 | 重启后键位回默认 | 走引擎官方的 `EnhancedInputUserSettings`，改完启动时自动应用 |

---

## 9. 顺便说一下还没做的两件事

1. **天赋数值是占位数**：6 个天赋的倍率/半径/冷却我填的是临时值，等你有策划数值了，直接改 `Source/My_Awaking_Game/Private/MyTalentAbilities.cpp` 一个文件就行。
2. **设计文档还是旧蓝图写法**：`docs/GAS与动作系统改造方案.md` 里 3.2 / 4.3 / 5.2 / 6.3 / 7.2 几节还写着"在编辑器里建 GA/GE 蓝图"，跟现在的全 C++ 方案不一致。要不要我一并改成 C++ 版？

---

## 附：本批新增 / 改动的文件

**新增（技能层，13 个文件对）**

```
Source/My_Awaking_Game/Public/MyBasicAttackAbility.h        + Private/MyBasicAttackAbility.cpp
Source/My_Awaking_Game/Public/MySharedAttackAbility.h       + Private/MySharedAttackAbility.cpp
Source/My_Awaking_Game/Public/MyTalentAbility.h             + Private/MyTalentAbility.cpp
Source/My_Awaking_Game/Public/MyTalentAbilities.h           + Private/MyTalentAbilities.cpp   (6 个元素)
Source/My_Awaking_Game/Public/MyUltimateAbility.h           + Private/MyUltimateAbility.cpp
Source/My_Awaking_Game/Public/GE_Damage.h                   + Private/GE_Damage.cpp
Source/My_Awaking_Game/Public/ExecCalc_Damage.h             + Private/ExecCalc_Damage.cpp
Source/My_Awaking_Game/Public/GE_Cooldown.h                 + Private/GE_Cooldown.cpp
```

**新增（Boss 层，9 个文件对）**

```
Source/My_Awaking_Game/Public/MyBossCharacter.h             + Private/MyBossCharacter.cpp      (改写成 C++ Boss 基类)
Source/My_Awaking_Game/Public/MyBossMeleeAbility.h          + Private/MyBossMeleeAbility.cpp   (近战普攻)
Source/My_Awaking_Game/Public/MyBossSkillAbility.h          + Private/MyBossSkillAbility.cpp   (范围技能)
Source/My_Awaking_Game/Public/GE_BossEnrage.h               + Private/GE_BossEnrage.cpp        (AttackSpeed ×2)
Source/My_Awaking_Game/Public/GE_DeathAura.h                + Private/GE_DeathAura.cpp         (每 10 秒掉 1%)
Source/My_Awaking_Game/Public/GE_InstantDeath.h             + Private/GE_InstantDeath.cpp      (到点致死)
Source/My_Awaking_Game/Public/BTService_BossPhase.h         + Private/BTService_BossPhase.cpp  (阶段检测)
Source/My_Awaking_Game/Public/BTTask_BossMelee.h            + Private/BTTask_BossMelee.cpp     (BT 节点)
Source/My_Awaking_Game/Public/BTTask_BossCastSkill.h        + Private/BTTask_BossCastSkill.cpp (BT 节点)
```

**改动（8 处）**

```
MyGameplayAbility.h/.cpp               → 加统一流程、目标索敌、冷却、Cue/蒙太奇槽位；再加「攻速缩放」和「冷却豁免」
MyGameplayTags.h/.cpp                  → 加 Data.CooldownDuration；再加 State.Boss.Enraged / State.Debuff.DeathAura / Cooldown.Boss.*
PlayerAbilitySystemAttributeSet.h/.cpp → 加属性钳制（生命/蓝量不能超范围）；再加 AttackSpeed 属性（默认 1.0）
GE_InitAttributes_FromGameInstance.cpp → 调整修饰符顺序（先上限、再当前值）
MyPlayerBase.cpp                       → BeginPlay 给自己挂 State.Team.Ally 松散标签
My_Awaking_Game.Build.cs               → 加 AIModule（行为树节点 / AIController / Blackboard 都在这个模块里）
```
