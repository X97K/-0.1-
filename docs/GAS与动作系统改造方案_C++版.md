# GAS 与动作系统改造方案 · C++ 版（新）

> **这份是新写的，替代旧的 `GAS与动作系统改造方案.md` 里那几节蓝图写法。**
> 旧文档**正文没改、没删**，留着当备份/对照（你偏好"多备份"），只在开头加了一行指路提示，免得以后翻到旧的照着做重。
>
> 哪几节被这份顶掉了：旧文档的 **3.2 / 3.3.1 / 4.3 / 5.2 / 6.3 / 7.2**。
> 那几节写的是「在编辑器里建 GA/GE 蓝图、在蓝图里连引脚」，而现在技能、效果、属性、Boss、行为树节点**全是 C++ 了**，照着旧的做会做重、还会打架（做重 = 同一件事两套实现互相覆盖）。
>
> 这份的写法约定：**「✅ 已完成」= C++ 侧我已经写好并编译通过，你别再动手；「⬜ 你要做」= 只在虚幻编辑器里能做的资产活。**

---

## 0. 一句话现状

**能算伤害、能进冷却、能狂暴、能倒计时致死，整套逻辑已经跑通了 —— 缺的只有"资产"和"行为树"。**

- ✅ **逻辑层（C++）100% 完成**：`Game` 目标 + `Editor` 目标都整编通过，无编译错误。
- ⬜ **资产层（编辑器）待做**：指资产、搭行为树、做薄壳蓝图、接 UI。
- ⬜ **表现层（编辑器）待做**：蒙太奇、特效、音效 —— 这些**不做也能玩**，代码是"有就播、没有就跳过"。

---

## 1. 分层口径：什么东西该写在哪

| 层 | 写在哪 | 举例 | 为什么 |
|---|---|---|---|
| **逻辑层** | **C++**（`Source/`） | 技能流程、伤害公式、属性容器、冷却、狂暴、倒计时 | 属性容器引擎只支持 C++；逻辑集中一处，改平衡只动一个文件 |
| **表现层** | **资产**（蓝图 / 蒙太奇 / Cue） | 攻击动画、命中特效、音效、死亡动画 | 美术能独立改，换资源不用重编译 |
| **行为层** | **资产**（行为树 / 黑板） | 距离阈值、走位、出招顺序 | 调手感只动资产 |
| **数据层** | **资产**（数据表 / 结构体） + GameInstance | 天赋数值、抽到哪个天赋 | 策划填表就能加内容 |

**一句话**：**"做什么"写在 C++，"看起来怎样"写在资产。**

---

## 2. C++ 侧清单（全部 ✅ 已完成，你不需要动）

### 2.1 玩家技能层

| 类 | 作用 |
|---|---|
| `MyPlayerBase` | 玩家 C++ 基类：ASC + 属性容器 + 输入绑定 + 技能授予 + 属性广播；开局挂 `State.Team.Ally` |
| `MyPlayerAbilitySystemComponent` | 玩家 ASC 子类：**按输入标签**授予 / 激活 / 回收技能 |
| `PlayerAbilitySystemAttributeSet` | 属性容器（玩家和 Boss 共用）：Health / MaxHealth / Mana / MaxMana / Attack / Defense / **AttackSpeed** / Damage |
| `MyGameplayAbility` | **所有技能的父类**：激活 → 冷却 → 播动画(有就播) → 延迟 → 结算 → 结束 |
| `MyBasicAttackAbility` / `MySharedAttackAbility` / `MyUltimateAbility` | 普攻 / 共有技能 / 统一大招 |
| `MyTalentAbilities`（6 个元素） | 土 / 火 / 金 / 水 / 木 / 全能，只有数字不同 |
| `GE_Damage` + `ExecCalc_Damage` | 伤害容器 + 公式 `max(1, 攻击×倍率 − 防御)` |
| `GE_Cooldown` | **一条 GE 服务所有技能**，时长走 SetByCaller，用动态标签区分是哪个技能在冷却 |
| `GE_InitAttributes_FromGameInstance` | 属性初始化搬运（6 条 SetByCaller，**先上限、后当前值**） |

### 2.2 Boss 层（本次新增）

| 类 | 作用 |
|---|---|
| `MyBossCharacter` | Boss C++ 基类：**原生 `UAbilitySystemComponent`**（挂自己身上）+ 实现 `IAbilitySystemInterface` + 属性初始化(100/12/1) + 授予两个招式 + 狂暴 + 死亡气息倒计时 + 死亡处理 |
| `MyBossMeleeAbility` | 近距离普攻（半径 250、冷却 1.5 秒） |
| `MyBossSkillAbility` | 中距离范围技能（半径 900、倍率 2.0、冷却极短） |
| `GE_BossEnrage` | 狂暴：`AttackSpeed` **×2** 并挂 `State.Boss.Enraged`（技能看到它就跳过冷却） |
| `GE_DeathAura` | 死亡气息：挂在**玩家**身上，每 10 秒掉 1% `MaxHealth`，一直挂着 |
| `GE_InstantDeath` | 致死：把当前生命 Override 成 0 |
| `BTService_BossPhase` / `BTTask_BossMelee` / `BTTask_BossCastSkill` | 行为树节点（C++ 类，**资产由你搭**） |

**Boss 的两个关键设计，别在资产里重复实现：**

- **攻速双倍不是一个开关，是一个属性**：`AttackSpeed` 被技能基类统一拿去缩放「蒙太奇播放速度」和「命中结算延迟」。所以狂暴一挂，Boss 所有招式一起变快，**技能代码一行都不用改**。
- **死亡气息用 C++ 定时器做"到点致死"**：没有用「把 GE 的周期设成 180 秒」那种偷懒写法。代价是这片逻辑在 `MyBossCharacter` 里；好处是不会被周期抑制策略之类的机制干扰。

### 2.3 改动过的现有文件（✅ 已完成）

| 文件 | 改了什么 |
|---|---|
| `MyGameplayAbility.h/.cpp` | 统一流程、索敌、冷却、Cue/蒙太奇槽位；**攻速缩放**（`PlayRate` / `HitDelay`）和**冷却豁免**（`CooldownSkipTags`） |
| `MyGameplayTags.h/.cpp` | 加 `Data.CooldownDuration`、`State.Boss.Enraged`、`State.Debuff.DeathAura`、`Cooldown.Boss.Melee`、`Cooldown.Boss.Skill` |
| `PlayerAbilitySystemAttributeSet.h/.cpp` | 属性钳制（生命/蓝量不超范围）+ 新增 `AttackSpeed`（默认 1.0） |
| `MyPlayerBase.cpp` | 开局挂 `State.Team.Ally` 松散标签 |
| `My_Awaking_Game.Build.cs` | 加 `AIModule`（行为树节点 / AIController / Blackboard 都在这个模块里） |

---

## 3. 逐节替换（对着旧文档的章节号看，免得你以为漏了）

### 3.1 替换旧 3.2「新建 · 蓝图/数据资产」

**旧写法**：建 12 个 GA/GE 蓝图。
**现在**：**一个都不用建了。**

- ❌ **不要**再建 `GA_BasicAttack` / `GA_Ultimate` / `GA_Talent_*` 这类蓝图 —— 它们已经是 C++ 类了（`MyBasicAttackAbility` 等）。
- ❌ **不要**再建 `GE_Damage` / `GE_Cooldown` / `GE_InitAttributes_FromGameInstance` 这类蓝图 GE —— 同样已经是 C++ 类。
- ✅ **要建的是"薄壳蓝图"（可选，只为挂表现资源）**：父类选对应的 **C++ 技能类**，只填 `Montage` / `Hit Cue Tag` 两个槽，然后用它**替换** Class Defaults 里的引用。见第 5 节。

> ⚠️ **两套实现不能并存**：旧的空蓝图（`Content/GAS/` 下那批）现在都是"建了没接线"的空壳。**留着不接线是安全的**，但**千万不要**把它们指到 Class Defaults 上 —— 那样等于用一个空的蓝图技能顶掉了 C++ 技能。

**清理建议**（可选，不急）：把 `Content/GAS/` 整个文件夹先复制一份到工程外当备份，确认没引用后再删。
⚠️ 例外：`Content/GAS/Data/DT_TalentAbility` 是**数据表**，留档别动。

### 3.2 替换旧 3.3.1「`BP_PlayerBase` 改造详细步骤」

**旧写法**：在蓝图里连 `Make Effect Context → Make Outgoing Spec → Assign Tag Set By Caller ×6 → Apply` 一大串。
**现在**：**这串全是 C++ 干的**（`AMyPlayerBase::InitAttributesFromGameInstance`，`BeginPlay` 自动调）。蓝图里**一个节点都不用连**。

**你在 `BP_PlayerBase` 里只剩 4 件事**（详见第 4 节 A）：
1. 重设父类为 `MyPlayerBase`
2. Class Defaults 里填 4 个 IA
3. Class Defaults 里填 3 个技能类
4. 删掉旧的 `Bind Action` 和直接 `Play Montage` 的节点；**不要再手动加 ASC / AttributeSet 组件**

### 3.3 替换旧 4.3「蓝图级操作：把 IA 接到 GAS 的输入标签上」

**旧写法**：蓝图里 `Bind Action` → 发输入标签。
**现在**：**输入绑定在 C++ 的 `AMyPlayerBase::SetupPlayerInputComponent` 里**，按键 → 发标签 → ASC 找到技能 → 激活。

**你只需要**：在 Class Defaults 里把 4 个 IA 填上（C++ 靠这些引用来 BindAction）。**蓝图事件图表里一行连线都不需要。**

> 顺带一句：`IA_BasicAttack` 想要"按住连发"的话，就是给它加一个 `Hold` 触发器 —— 这属于 **IA 资产**的活，跟 GAS 无关。

### 3.4 替换旧 5.2「天赋技能：数据驱动的做法」

**旧写法**：给 `ST_Talent` 加一列 `TSoftClassPtr<GameplayAbility>`，去 `DT_Talent` 里填 6 个 GA 类。
**现在**：**走 GameInstance 存一个技能类**，比改数据表更省事，也避开了"读档时把技能类全加载"的问题。

为什么改成这样：天赋技能类**只有 6 个、是 C++ 类**，用不着绕一层数据表；而且旧写法要"新增结构体字段 + 改数据表 + 可能重导入"，改一次要动三个资产。

**你现在要做的**只有一处：在**觉醒流程末尾**（就是 `CalcFinalAttributes` 算完、`Set FinalHP / FinalMP / FinalAttack / FinalDefense` 那一串旁边），按 `E_ElementType` 分支加 `Set Selected Talent Ability Class` 节点。

> ⚠️ **这个 Set 节点加在 `BP_MyGameInstance` 上**（就是"Set FinalHP…"那一片的地方），**不是加在 `BP_PlayerBase` 上**。
> 原因：抽天赋发生在觉醒地图，那时玩家角色还没生成，没地方写。

| 天赋 | 填哪个 C++ 类 |
|---|---|
| 土 | `MyTalentAbility_Earth` |
| 火 | `MyTalentAbility_Fire` |
| 金 | `MyTalentAbility_Metal` |
| 水 | `MyTalentAbility_Water` |
| 木 | `MyTalentAbility_Wood` |
| 全能 | `MyTalentAbility_Omni` |
| 觉醒失败（第 7 个分支） | **留空**（不授予天赋技能） |

授予动作本身在 C++：`AMyPlayerBase::BeginPlay` → `GrantTalentAbilityFromGameInstance()`，并且**会自动先回收上一次的天赋技能**，所以反复觉醒换天赋不会"按一次键触发两个技能"。

> **还留着一个口子（读档）**：`BP_SaveGame` 存的是 `AwakenedTalent`（`ST_Talent`），**没存技能类**。所以"关掉游戏 → 重开 → 直接读档进战斗图"这种情况，GameInstance 是新的、字段是空的 → 不会授予天赋技能。
> 修法二选一：① 蓝图侧读档时再走一遍"元素 → 技能类"的分支然后 Set 一次；② 我给你加一个 `BlueprintCallable` 接口，读档时把元素编号传进来，C++ 自己映射 + 授予（更省事，推荐）。要做的话说一声。

### 3.5 替换旧 6.3「大招的蓝图节点级思路」

**旧写法**：蓝图里 `GetAllActorsOfClass` 遍历 + 逐个判半血 + 构造斩杀 Spec。
**现在**：**全在 `MyUltimateAbility` 的 C++ 里**，蓝图侧**零节点**。

实际实现口径（和旧文档略有出入，以这个为准）：
- 半血以下 → **直接斩杀**（`ApplyModToAttribute(Health, Override, 0)`）
- 半血以上 → 吃 `2.0` 倍率伤害
- 队友伤害开关：技能类上的 `bCanHitAllies`（**Class Defaults 里能改**，不用写蓝图逻辑）

### 3.6 替换旧 7.2「表现层」

| 表现 | 现在走什么 | 谁配 |
|---|---|---|
| 技能动画 | 技能 C++ 类上的 `Montage` 槽 → `ASC->PlayMontage(...)`，播放倍率 = `AttackSpeed` | **薄壳蓝图**里指（见第 5 节） |
| 命中/斩杀特效音效 | 技能 C++ 类上的 `HitCueTag` 槽 → `K2_ExecuteGameplayCue` | **薄壳蓝图**里指 + 建 `GameplayCueNotify` 资产 |
| 音效母版 | 复用已有的 `SC_Master` / `SM_Master` | 你原来的接法不变 |

> ⚠️ **坑（老规矩）**：Cue 标签**必须以 `GameplayCue.` 开头**，否则不触发且不报错。我们预置的是 `GameplayCue.Combat.Hit` / `GameplayCue.Ultimate.Execute`。
> ⚠️ **坑**：用蒙太奇的话，角色的 SkeletalMesh 要开 `AlwaysTickPoseAndRefreshBones`，否则离屏角色停 Tick 会让技能卡住不结束。

---

## 4. ⬜ 你要在虚幻里做的事（清单，按优先级排）

> 前置：**先重开编辑器**。C++ 的 Game + Editor 目标都已经整编过了，直接开就能用。

### A. `BP_PlayerBase`（`Content/BP_Player/GamePlay/BP_PlayerBase`）—— 最优先

- [ ] **A1** 重设父类：`文件 → 重设父类` → 选 `MyPlayerBase`（搜不到就说明编辑器还是旧二进制，重开一次）
- [ ] **A2** 删掉事件图表里旧的 `Bind Action`（那 4 个 IA）和直接 `Play Montage` 的那串逻辑
- [ ] **A3** **确认不要再加** `AbilitySystemComponent` / `AttributeSet` 组件 —— C++ 构造函数已经建好了，再加一份会变成两套
- [ ] **A4** Class Defaults → 分类 `Input`，填 4 个 IA：

| 字段 | 填哪个 |
|---|---|
| `Basic Attack Action` | `IA_BasicAttack` |
| `Shared Skill Action` | `IA_Skill01` |
| `Talent Skill Action` | `IA_Skill02` |
| `Ultimate Action` | `IA_Ultimate` |

- [ ] **A5** Class Defaults → 分类 `GAS|Abilities`，填 3 个技能类：

| 字段 | 填哪个 |
|---|---|
| `Basic Attack Ability Class` | `MyBasicAttackAbility` |
| `Shared Attack Ability Class` | `MySharedAttackAbility` |
| `Ultimate Ability Class` | `MyUltimateAbility` |

> 天赋技能**不在这里填**，它由觉醒流程写进 GameInstance、玩家 `BeginPlay` 自动授予（见 C）。

### B. `BP_MyGameInstance`（`Content/BP_Player/GamePlay/BP_MyGameInstance`）

- [ ] **B1** 在觉醒流程末尾、`Set FinalHP / FinalMP / FinalAttack / FinalDefense` 那一片旁边，按 `E_ElementType` 分支加 `Set Selected Talent Ability Class`，6 个分支填上第 3.4 节表格里的类，第 7 个（无觉醒）留空
- [ ] **B2**（这步一步就能验收）选完职业进战斗图，按天赋技能键能触发 → 成功

### C. `BP_Boss`（Boss 蓝图）

- [ ] **C1** 重设父类为 `MyBossCharacter`（如果还没）
- [ ] **C2** Class Defaults：`Melee Ability Class` / `Skill Ability Class` / 三个 GE 类**构造函数已经默认指好了**，没换过就什么都不用填
- [ ] **C3** 数值随手可调：`Boss|Attributes` → `Max Health Value 100` / `Attack Value 12` / `Defense Value 1`；`Boss|Enrage` → `Enrage Health Percent 0.5`；`Boss|DeathAura` → `Death Aura Timeout 180`
- [ ] **C4** `AIController Class` 指到一个 AIController；`Auto Possess AI` = `Placed in World or Spawned`
- [ ] **C5**（有动画/特效才做）在蓝图里实现两个表现事件：`OnBossEnraged`（吼叫/变色）、`OnBossDied`（死亡动画）。不实现也能跑

### D. 行为树 / 黑板资产（Boss 的"脑子"，由你搭）

> C++ 侧的**节点类**都写好了，BT / BB **资产**由你搭 —— 距离阈值、走位这些"手感"参数放资产里才能随手调。

- [ ] **D1** 建黑板 `BB_Boss`，至少这三把钥匙：

| 键名 | 类型 | 谁写 | 谁读 |
|---|---|---|---|
| `BossPhase` | Int | `BTService_BossPhase` | 行为树分支（0 = 常规，1 = 狂暴） |
| `bIsDead` | Bool | C++ 的 `HandleDeath` | 你自己的 Decorator：`bIsDead == false` 才继续 → 等于"中止全树" |
| `TargetActor` | Object(Actor) | 你自己的寻敌节点 | Task 里取玩家位置 |

- [ ] **D2** 建行为树 `BT_Boss`，可照这个骨架（近 → 中 两段够用）：

```
BT_Boss
└─ Selector
   └─ Sequence
      ├─ Service: BTService_BossPhase          ← 每 0.25 秒刷阶段号；到半血顺带挂狂暴
      ├─ Decorator: bIsDead == false           ← 死了全树停
      └─ Selector
         ├─ Sequence                           ← 近距离：普攻
         │  ├─ Decorator / Service：距离 ≤ 250
         │  └─ Task: BTTask_BossMelee
         └─ Task: BTTask_BossCastSkill         ← 中距离：范围技能（半径 900，站远也能打到）
```

- [ ] **D3** AIController 上挂 `BB_Boss` + `BT_Boss`

> 想加第三个招式：C++ 加一个技能类 + `MyBossCharacter` 加一个句柄 + 加一个 BTTask + 行为树加一个节点，**互不影响**。

### E. UI 血条 / 蓝条

- [ ] **E1** `W_StatsPanel` 改成 Bind `AMyPlayerBase` 上的 `OnAttributeChanged` 广播（`Attribute / OldValue / NewValue` 三个参数），血条蓝条跟着动，**不用每帧轮询**

### F. 表现层（想加动画/特效时再做，不做也能玩）

- [ ] **F1** 每个想加动画的技能做一个**薄壳蓝图**（做法见第 5 节）
- [ ] **F2** 建 `GameplayCueNotify` 资产挂在 `GameplayCue.Combat.Hit` / `GameplayCue.Ultimate.Execute` 上出特效音效

---

## 5. 怎么加动画 / 特效（薄壳蓝图，不用改代码）

1. 内容浏览器右键 → `蓝图类` → 搜 **对应的 C++ 技能类**（例：`MyBasicAttackAbility`）→ 存成 `BP_GA_BasicAttack`
2. 打开它 → Class Defaults：
   - `Montage` → 拖入攻击动画
   - `Hit Cue Tag` → 填 `GameplayCue.Combat.Hit`
   - 有动画之后，把 `Hit Delay` 调成"刀砍到人那一帧"的时间（比如 `0.35`），手感才对
3. 回到引用它的地方，把引用**换成这个蓝图**（玩家：`BP_PlayerBase` 的 Class Defaults；Boss：`BP_Boss` 的 Class Defaults）

**好处**：不动一行 C++、不用重编译，随时换资源。

---

## 6. 验收清单

### 6.1 玩家侧

| # | 操作 | 期望 |
|---|---|---|
| 1 | 按普攻键 | 250 范围内最近的有 ASC 的敌人掉血，数值 = `max(1, 攻击×1.0 − 目标防御)` |
| 2 | 0.8 秒内连按普攻 | 第二次不生效（冷却生效） |
| 3 | 按通用技能键 | 半径 300 内**所有**敌人一起掉血，倍率 1.5 |
| 4 | 按大招键 | 半径 1500 内、血量 ≤ 上限 50% 的敌人**直接归零**；高于 50% 的吃 2.0 倍率伤害 |
| 5 | 天赋技能 | 选完职业进战斗图，按键能触发（没动画也要掉血/进冷却） |
| 6 | 血条 | 掉血时血条跟着动（走 `OnAttributeChanged` 广播） |
| 7 | 移动/跳跃/视角 | 不受影响 |

### 6.2 Boss 侧

| # | 期望 |
|---|---|
| 1 | 打 Boss 时它的血会掉（ASC 通了） |
| 2 | 开局玩家身上就有死亡气息，每 10 秒掉一次血（掉的是**玩家的血**） |
| 3 | 把 Boss 打到 50% 以下 → 自动狂暴（技能不再进冷却、有动画的话变快） |
| 4 | 把 Boss 打死 → 玩家的气息消失、180 秒倒计时也停（不会陪着死） |
| 5 | 不打死 Boss 硬撑 180 秒 → 玩家直接死 |

> 调试诀窍：想看第 5 条就快点，把 `Death Aura Timeout` 临时改成 `10`；想看第 4 条，把 `Max Health Value` 调到 `5`。

### 6.3 没反应时怎么排查

1. **按键完全没反应** → ① 4 个 IA 是不是没填（第 4 节 A4）；② 蓝图里旧 `Bind Action` 是不是还留着（两套绑定打架）
2. **打到了但不掉血** → 目标身上没有 ASC（Boss 蓝图父类是不是 `MyBossCharacter`）
3. **数值是 0 或怪值** → 属性没初始化。看 `BP_MyGameInstance` 的 `Final*` 有没有值、有没有跑完觉醒流程
4. **伤害一直是 1** → 防御比"攻击×倍率"还高（公式下限是 1），去 `ExecCalc_Damage.cpp` 调
5. **类选择器搜不到新类** → Editor 目标没整编 / 编辑器没重开

---

## 7. 坑速查（都在本项目踩过）

| 坑 | 现象 | 怎么办 |
|---|---|---|
| Live Coding 占互斥体 | `Unable to build while Live Coding is active` | 关掉编辑器再整编；Live Coding **不能新增 C++ 类** |
| 新增类搜不到 | 类选择器里没有 `MyBossCharacter` 等 | 整编 **Editor** 目标 + 重开编辑器 |
| 属性初始化灌成 0 | 血量/攻击全是 0 | 初始化 GE 里**先上限、再当前值**（已修好，别改回去） |
| 文件编码 | `C2001 / C4819`、中文注释乱码 | `Source` 下 `.h/.cpp/.cs` 必须是 **UTF-8 with BOM** |
| GameplayCue 不触发 | 没特效没声音 | ① 标签必须以 `GameplayCue.` 开头；② 得有对应的 GameplayCueNotify 资产 |
| 蒙太奇技能卡住不结束 | 技能一直不结束 | SkeletalMesh 开 `AlwaysTickPoseAndRefreshBones` |
| 玩家被 Boss 当成自己人 | Boss 打不到玩家 | 玩家带 `State.Team.Ally`；所以 Boss 两个技能开了 `bCanHitAllies`，**别关** |
| 键位改了不生效 | 重启后回默认 | 走 `EnhancedInputUserSettings`，改完启动时自动应用 |

---

## 8. 备份提醒（你强调的"多备份"）

- 旧的 `docs/GAS与动作系统改造方案.md` **保留原样**，这份是新的一份，两份都在。
- 要清理 `Content/GAS/` 下的旧空蓝图时，**先整目录复制一份到工程外**再删。
- 改蓝图前，把要改的那几个（`BP_PlayerBase` / `BP_MyGameInstance` / `BP_Boss`）各复制一份出来当存档点。
