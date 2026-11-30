# GAS 与动作系统改造方案（普攻 + 共有技能 + 天赋技能 + 统一大招）

> ⚠️ **本文档已部分作废：3.2 / 3.3.1 / 4.3 / 5.2 / 6.3 / 7.2 六节写的是「在编辑器里建 GA/GE 蓝图」的旧做法，
> 而技能、效果、属性、Boss、行为树节点现在全是 C++ 了。请看新版：`docs/GAS与动作系统改造方案_C++版.md`。
> 本文档正文未改（留档对照用），只在开头加了这一行指路提示。**

> 承接两份设计底稿：`GAS技能系统选型与三职业技能设计.md` 与 `GAS动作系统与天赋技能设计.md`。
> **但技能构成已按最新拍板收敛**，不照抄原文的「3 技能 + 大招」。
> 项目环境：**UE 5.3（`EngineAssociation = 5.3`）**，当前为纯蓝图工程（无 `Source/`）。
>
> 写作约定：文中凡是标 **【已核实】** 的，是我这次真的读文件/扫资产确认过的；标 **【需编辑器确认】** 的，是需要你打开编辑器肉眼核对的。白话为主，能拆的步骤都编号。

---

## 0. 这次到底改了什么（先看结论）

| 项 | 旧设计（两份底稿） | 新方案（这次） |
|---|---|---|
| 技能数量 | 普攻 + 技能1/2/3 + 大招（每职业 5 个） | **普攻 + 共有技能 + 天赋技能 + 大招（4 个）** |
| 技能来源 | 职业基座 5 个 + 天赋 2 个 | **职业无关：普攻/共有技能/大招对所有职业一样，只有天赋技能随觉醒天赋变** |
| 大招 | 各职业不同（狂暴 / 流星 / 万兽奔腾） | **统一版**：满足条件后**斩杀全场「半血以下」角色**，且带一个「是否连队友一起斩」的开关 |
| 输入槽 | Skill01 / Skill02 / Skill03 三槽 | **Skill01（共有技能）+ Skill02（天赋技能）两槽**，Skill03 退役 |

**一句话概括**：把「3 个技能槽」压成「1 个大家都有的攻击技能 + 1 个看天赋决定的技能」，大招先做一个所有职业通用的斩杀，技能释放走 GAS，动画/特效/音效仍走蓝图表现层。

**为什么这么改**：槽位少 → 玩家操作记忆短、UI 简单；职业差异不靠「技能多」而靠「天赋技能不同」体现，正好接住你已有的「觉醒抽天赋」玩法；后面想加新技能，只加数据行 + 一个 GA 资产，不改输入结构（第 5 节详说）。

---

## 1. 总览：改完后四样东西各落在哪一层

以「1 名战士 + 抽到水天赋」为例：

| 槽位 | 玩家按什么 | 输入层（Enhanced Input） | 资产层（GAS） | 表现层（蓝图） |
|---|---|---|---|---|
| 普攻 | 鼠标左键（默认） | `IA_BasicAttack` | `GA_BasicAttack`（可长按连发/连段） | Montage + Cue（特效/音效） |
| **共有技能** | `1` 键 | `IA_Skill01`（**保留**，标了可重绑） | `GA_SharedAttack`（**所有职业同一个**） | Montage + Cue |
| **天赋技能** | `2` 键 | `IA_Skill02`（**保留但改用途**，标了可重绑） | `GA_Talent_*`（按天赋选择，**每个天赋一个**） | Montage + Cue |
| 大招 | `R` 键 | `IA_Ultimate`（**保留**，标了可重绑） | `GA_Ultimate`（**统一版**，只此一个） | Montage + Cue（斩杀特效） |
| ~~技能3~~ | ~~`3` 键~~ | `IA_Skill03`（**退役**，从 IMC 摘掉，资产留档不删） | — | — |

> **关键点**：共有技能和天赋技能**都是攻击技能**，所以「所有职业都有攻击手段」这个要求天然满足；天赋只是决定「第 2 个攻击技能长什么样」（可能是攻击，也可能是回血/加防/控制——见第 5 节）。

---

## 2. 第 0 步：前置条件（必须先做，否则 GAS 跑不起来）

### 2.1 当前工程状态（✅ = 这次已核实/已办妥）

| 检查项 | 现状 | 结论 |
|---|---|---|
| `GameplayAbilities` 插件 | ✅ 已启用（`.uproject` 里已加 `{"Name":"GameplayAbilities","Enabled":true}`） | 已办妥，重启编辑器后生效 |
| `GameplayTags` 插件 | UE5 默认就开着（不写进 `.uproject` 也生效） | 不用管 |
| `GameplayTasks` 插件 | UE5 默认就开着（GAS 的依赖） | 不用管 |
| `EnhancedInput` | ✅ 已在用（增强输入目录、IMC、IA 全套都在） | 无需额外开（5.3 已内置） |
| `Source/` C++ 模块 | ✅ 已建好：`Source/My_Awaking_Game/`（`Public/` + `Private/` + `.Build.cs` + 两个 `.Target.cs`） | 已建 |
| 模块依赖 | ✅ `Build.cs` 里已含 `EnhancedInput / GameplayAbilities / GameplayTags / GameplayTasks` | 已加 |
| C++ 能不能编译 | ✅ **已实测通过**：`My_Awaking_Game`（Game 目标）25 个动作全成功，含 Link | 通过 |

> ⚠️ **这次真正卡住的坑（务必记住）**：只要 **Unreal 编辑器还开着**，它就占着一个叫 `LiveCoding` 的全局互斥体，UBT 会直接拒绝编译并抛：
> `Unable to build while Live Coding is active. Exit the editor and game, or press Ctrl+Alt+F11...`
> **正确做法**：改完 C++ → **先关编辑器** → 再整编。Live Coding（编辑器里 Ctrl+Alt+F11）**只能改函数体，不能新增/新增 C++ 类**，所以第 0 步这种「加新类」的活必须整编。

> ⚠️ **另一个隐藏前提（比插件更容易卡住）**：建 C++ 模块需要本机装了 **Visual Studio 2022 + “使用 C++ 的游戏开发”工作负载**（还要 Windows SDK）。没装的话 `工具 → 新建 C++ 类` 会直接失败。本机已确认装好（VS2022 14.36.32548 + Win10 SDK 10.0.26100）。

> ⚠️ **为什么非要 C++**：GAS 里 `AttributeSet`（属性：血/蓝/攻/防）**官方只支持 C++ 写**，蓝图读得到但建不了、clamp 也做不了。所以哪怕你偏好蓝图，也**绕不开最小的一段 C++**——这也正是两份底稿反复强调「第一道门槛」的原因。逻辑（GA/GE）和表现（Montage/特效/音效）**仍然可以全用蓝图**，只有「属性容器」这段落 C++。

### 2.2 操作步骤（①②③④ 已全部办妥，只剩 ⑤ 收尾）

- [x] **① 开插件** —— 已做：`.uproject` 的 `Plugins` 里已加 `GameplayAbilities`。若还没重启过编辑器，重启一次。
- [x] **② 建 C++ 模块** —— 已做：`Source/My_Awaking_Game/`（`Public/`、`Private/`、`My_Awaking_Game.Build.cs`、`My_Awaking_Game.Target.cs`、`My_Awaking_GameEditor.Target.cs`）。
- [x] **③ 加模块依赖** —— 已做：`PublicDependencyModuleNames` = `Core, CoreUObject, Engine, InputCore, EnhancedInput, GameplayAbilities, GameplayTags, GameplayTasks`。
- [x] **④ 编译** —— 已做：`Game` 目标编译 + 链接通过（25/25 动作成功）。
- [ ] **⑤ 收尾（唯一剩下的一步）**：**关掉正在运行的编辑器** → 在 VS 里把 `Development Editor` 目标整编一次 → 重新打开编辑器。做完这步，编辑器里才能在下拉里选到 `MyPlayerBase` / `MyGameplayAbility` 这些新类。

### 2.3 谁挂 ASC / 属性归谁（架构口径）

| 对象 | ASC（能力系统组件）挂哪 | AttributeSet（属性）归谁 | 理由 |
|---|---|---|---|
| 玩家 | **挂 `PlayerState`**（老手做法） | 玩家自己的 AttributeSet | 角色死亡/重生时属性和冷却不会被清掉重建 |
| Boss / 敌人 | **挂自己（Character）** | 敌人自己的 AttributeSet | 敌人是一次性 Actor，不需要状态持久化 |

```
玩家链：BP_PlayerBase (ACharacter)  ──Owner──  Player_PC ── PlayerState（挂 ASC + AttributeSet）
敌人链：BP_BossCharacter (ACharacter) ── 构造函数里 CreateDefaultSubobject<ASC>()
```
> **本次 C++ 已经按「挂 Character」这版实现好了**：`AMyPlayerBase` 构造函数里 `CreateDefaultSubobject` 出 ASC + AttributeSet，ASC 设了 `SetIsReplicated(true)` 和 `Mixed` 复制模式，`GetAbilitySystemComponent()` 也实现了。等战斗稳定后想迁 `PlayerState`，只动 `GetAbilitySystemComponent()` 一处，技能逻辑不受影响。**但 AttributeSet 一定要 C++，别用蓝图硬怼。**

### 2.4 【已核实】属性数值从哪来（别算两遍）

你现在的流程是：`BP_Awaking` 抽天赋 → `W_PlayerClass` 选职业 → `CalcFinalAttributes` 算出 `FinalHP/FinalMP/FinalAttack/FinalDefense` → 存进 `BP_MyGameInstance`。

GAS 侧只做**搬运**：`PossessedBy` 时读 `BP_MyGameInstance` 的 `Final*` 值 → 用 `GE_InitAttributes`（每条属性一个 SetByCaller）灌进 AttributeSet。
> ⚠️ **绝对不要在这里再乘一次天赋系数**——天赋系数已经在 `CalcFinalAttributes` 里乘过了，再乘一次数值直接失控。

### 2.5 留档：这次修掉的 3 个 C++ 编译错误

新建类时踩到 3 个硬伤，都已修好（现在编译通过），记下来免得以后再犯：

| # | 位置 | 症状 | 原因 / 修法 |
|---|---|---|---|
| 1 | `MyPlayerBase.h` | `error C2143: 语法错误: 缺少“;”(在“*”的前面)`，连带 `.gen.cpp` 报「不是 `AMyPlayerBase` 的成员」 | **前向声明的名字和成员类型不一致**：声明的是 `UMyAbilitySystemComponent`，成员却写 `UMyPlayerAbilitySystemComponent*`。→ 前向声明必须与成员类型逐字一致 |
| 2 | `MyPlayerBase.cpp` | `error C2065: “UMyAttributeSet”: 未声明的标识符` | 用了不存在的类名 → 改成实际类名 `UPlayerAbilitySystemAttributeSet` |
| 3 | `PlayerAbilitySystemAttributeSet.h` | 属性是空壳、继承的是引擎测试类 | 原来继承 `UAbilitySystemTestAttributeSet` → 改成继承 `UAttributeSet`，补 `ATTRIBUTE_ACCESSORS` 宏 + 7 个属性 |

> **附带修的**：`Source` 下所有 `.h/.cpp/.cs` 统一转成 **UTF-8 with BOM**（中文注释存成 GBK 会被 MSVC 误读，报 C2001/C4819）。
> **排查提示**：UBT 的日志默认在 `%LOCALAPPDATA%\UnrealBuildTool\Log.txt`；想让它写到工程里，可以给命令行加 `-Log="…\Saved\Logs\ubt_build.txt"`。

---


## 3. 资产清单（新建 / 改造 / 退役 一目了然）

### 3.0 总览（一眼看进度）

| 分类 | 数量 | 现状 |
|---|---|---|
| 🟩 **新建 · C++ 类** | 3 | **✅ 全部完成，已实测编译通过** |
| 🟦 **新建 · 蓝图/数据资产** | 9 条（含 6 个天赋技能，实际 14 个资产） | ⬜ 待建（在编辑器里做，见 3.2） |
| 🟨 **改造 · 已有资产** | 7 项要改 + 4 项只复用 | ⬜ 待改（见 3.3） |
| 🟥 **退役 · 资产** | **0** | ✅ 本项目没有需要退役的东西（见 3.4） |

命名统一沿用底稿风格：`GA_`=技能、`GE_`=效果，全部收进 `Content/GAS/` 一个文件夹——**将来想砍掉整个技能系统，删这一个文件夹就行，不会散落各处**。

---

### 3.1 新建 · C++ 类（✅ 已完成 3/3）

| # | 文件 | 实际类名 | 作用 | 状态 |
|---|---|---|---|---|
| 1 | `Source/My_Awaking_Game/Public/PlayerAbilitySystemAttributeSet.h` | `UPlayerAbilitySystemAttributeSet` | 属性容器：`Health / MaxHealth / Mana / MaxMana / Attack / Defense / Damage`，7 个属性都配好了 `ATTRIBUTE_ACCESSORS`（蓝图可直接 Get/Set） | ✅ |
| 2 | `Source/My_Awaking_Game/Public/MyPlayerAbilitySystemComponent.h` | `UMyPlayerAbilitySystemComponent` | 继承 `UAbilitySystemComponent`，目前是空骨架；「按输入标签授予/激活/回收」的接口等到第 4 节再加 | ✅ |
| 3 | `Source/My_Awaking_Game/Public/MyGameplayAbility.h` | `UMyGameplayAbility` | 所有 GA 蓝图的父类，已设 `InstancedPerActor` + `LocalOnly`；以后公共改动只改这一处 | ✅ |

**已经挂好的地方**：`AMyPlayerBase`（`Source/.../Public/MyPlayerBase.h` + `Private/MyPlayerBase.cpp`）构造函数里 `CreateDefaultSubobject` 出了 ASC + AttributeSet，ASC 设了 `SetIsReplicated(true)` + `Mixed` 复制模式；`GetAbilitySystemComponent()` 也已实现（实现了 `IAbilitySystemInterface`）。另一个 `AMyBossCharacter` 目前还是普通 `ACharacter`，**没挂 ASC**（按 2.3 的口径，等做 Boss 战时再加）。

> ⚠️ **命名提醒**：底稿里写的是 `WakingAttributeSet` / `WakingAbilitySystemComponent` / `WakingGameplayAbility`，**实际建的是上面这三个 `My*` / `Player*` 前缀的类**，功能一一对应。**别再去建一套 `Waking*`**——两套同类并存会互相打架。

---

### 3.2 新建 · 蓝图/数据资产（⬜ 待建，全部在编辑器里做）

> 【已核实】`Content/GAS/` 目录**目前还不存在**；全工程扫 `GA_*` / `GE_*` / `*Ability*` / `*Attribute*` 结果都是 0。建第一个资产时 UE 会自动把目录建出来。

| # | 建议路径 | 命名 | 类型 / 父类 | 作用 | 状态 |
|---|---|---|---|---|---|
| 4 | `Content/GAS/Abilities/` | `GA_BasicAttack` | 蓝图，**父类 = `MyGameplayAbility`** | 普攻（支持按住连发） | ⬜ |
| 5 | `Content/GAS/Abilities/` | `GA_SharedAttack` | 蓝图，**父类 = `MyGameplayAbility`** | **共有攻击技能（所有职业共用这一个）** | ⬜ |
| 6 | `Content/GAS/Abilities/Talent/` | `GA_Talent_Fire` / `_Metal` / `_Water` / `_Wood` / `_Earth` / `_Omni` | 蓝图 ×6，**父类 = `MyGameplayAbility`** | **天赋专属技能，每个天赋一个**（第 5 节） | ⬜ |
| 7 | `Content/GAS/Abilities/` | `GA_Ultimate` | 蓝图，**父类 = `MyGameplayAbility`** | **统一大招**（第 6 节） | ⬜ |
| 8 | `Content/GAS/Effects/` | `GE_Damage` | 蓝图化 GE，**父类 = `GameplayEffect`**（引擎自带） | 通用伤害 | ⬜ |
| 9 | `Content/GAS/Effects/` | `GE_UltimateExecute` | 蓝图化 GE，**父类 = `GameplayEffect`** | 大招斩杀（把血量打到 0） | ⬜ |
| 10 | `Content/GAS/Effects/` | `GE_Cooldown_*` | 蓝图化 GE，**父类 = `GameplayEffect`** | 冷却（每个技能一个，或共用 + SetByCaller 时长） | ⬜ |
| 11 | `Content/GAS/Effects/` | `GE_InitAttributes_FromGameInstance` | 蓝图化 GE，**父类 = `GameplayEffect`** | 属性初始化搬运（每条属性一个 SetByCaller） | ⬜ |
| 12 | `Content/GAS/Data/` | `ST_Talent` 加字段（或另建 `DT_TalentAbility`） | 结构体 + 数据表（**没有"父类"这回事**） | 天赋 → GA 的映射 | ⬜ |

> **别搞混这两家（这次特别说明一下）**：
> - **`GA_*`（技能，4~7 行）** —— 父类**统一选我们自己的 `MyGameplayAbility`**。做法：内容浏览器右键 → `蓝图类` → 在 "所有类" 里搜 `MyGameplayAbility`。
>   （**前提**：得先关掉编辑器整编一次，否则类还没进编辑器，搜不到。）
> - **`GE_*`（效果，8~11 行）** —— 父类**是引擎自带的 `GameplayEffect`（C++ 叫 `UGameplayEffect`）**，别也不能换成 `MyGameplayAbility`。做法：内容浏览器右键 → `蓝图类` → 在 "所有类" 里搜 `GameplayEffect`。
> - **第 12 行**是结构体 + 数据表，**没有继承关系**。
>
> 一句话对照：**`GA_` 是"释放动作"，`GE_` 是"改数值的结果"**。技能（GA）里可以调多个效果（GE），效果不会反过来调技能。

> **关于 `AbilitySet`（可选）**：两份底稿推荐 Lyra/GASCompanion 的 `AbilitySet`（一个 DataAsset 打包「技能 + 输入标签 + 等级」）。本方案技能少（4 个），**第一版不用它**，直接在角色里逐个 `GiveAbility`；但目录 `Content/GAS/Data/` 留着，将来技能变多再引入，不用动现有 GA。
> **插入友好度**：以后想加「第 3 个技能」＝ 加 1 行数据表 + 1 个 `GA_*` 蓝图，输入结构和 UI 一行都不用改。

---

### 3.3 改造 · 已有资产（⬜ 待改）

> 【已核实】路径和现状都实际扫过，括号里是这次的真实发现。

| 资产 | 路径 | 要改成什么 | 现状 |
|---|---|---|---|
| `BP_PlayerBase` | `Content/BP_Player/GamePlay/` | **父类从 `Character` 改成 `MyPlayerBase`**；`BeginPlay` 里读 `BP_MyGameInstance` 的 `Final*` → 套 `GE_InitAttributes` 灌属性 | ⬜ 已核实：它的 `NativeParentClass` 现在还是 `/Script/Engine.Character` |
| `BP_MyGameInstance` | 同上 | 小改：加 `ClearAbilitySet` / 重开流程时回收已授予的技能 | ⬜ |
| `Player_PC` | 同上 | 第一版**不用改**（ASC 挂在 Character 上）；等将来迁 `PlayerState` 才在这建 PlayerState | 保持 |
| `基础`（IMC） | `Content/BP_Player/增强输入/` | 已核实映射正好 6 条：`IA_BasicAttack` / `IA_Menu` / `IA_Skill01` / `IA_Skill02` / `IA_Stats` / `IA_Ultimate` —— **正好就是我们要的，不用删减** | ✅ 不用改 |
| `IA_BasicAttack` | 同上 | 补勾「可重绑」（Player Mappable Key），让玩家能改普攻键 | ⬜ |
| `IA_Skill01` / `IA_Skill02` / `IA_Ultimate` | 同上 | 资产本身已标可重绑 → **只需在蓝图里改「触发什么」**（改成向 ASC 发输入标签） | ✅ 资产层面不用改 |
| `ST_Talent` / `DT_Talent` | `Content/Data/` | 加「天赋 → GA」字段（现在只有 `Name` / `Description` / `Icon` / `ElementType` / `Weight`，**没有技能字段**） | ⬜ |
| `ST_Class` / `DT_Class` | `Content/Data/` | 可选：加「共有技能」字段（现在只有 `ClassID` / `ClassName` / `Icon` / `Description`）。想让各职业共有技能不同才需要 | 可选 |
| `E_ElementType` / `E_AwakenState` | `Content/Data/` | 复用，天赋判定靠它 | 复用 |
| `SC_Master` / `SM_Master` | `Content/BP_Player/GamePlay/` | 复用为特效/音效表现母版 | 复用 |
| `W_StatsPanel` | `Content/UMG/` | 改成监听 AttributeSet 的委托（血条/蓝条不再直接读变量） | ⬜ |
| `BP_MyPlayerBase`（动画蓝图） | `Content/BP_Player/动画/` | 普攻/技能的 Montage 挂点 | ⬜ |

#### 3.3.1 `BP_PlayerBase` 改造详细步骤（本次重点）

**第 0 步（前置，必须先做）**：关掉编辑器 → 在 VS 里整编 `Development Editor` → 重开编辑器。不然「重设父类」的类列表里**搜不到** `MyPlayerBase`。

**第 1 步：先把 `GE_InitAttributes_FromGameInstance` 建出来**（属性初始化要用它，顺序不能反）

- 位置 `Content/GAS/Effects/`：内容浏览器右键 → `蓝图类` → 所有类里搜 `GameplayEffect` → 命名 `GE_InitAttributes_FromGameInstance`
- `Duration Policy` 选 **Instant**
- `Modifiers` 加 6 条，**全部 `Modifier Op = Add`**、**`Magnitude Calculation Type = SetByCaller`**：

| Attribute | SetByCaller 的 Data Tag | 值从哪来 |
|---|---|---|
| `Health` | `Data.Health` | GI 的 `FinalHP` |
| `MaxHealth` | `Data.MaxHealth` | GI 的 `FinalHP` |
| `Mana` | `Data.Mana` | GI 的 `FinalMP` |
| `MaxMana` | `Data.MaxMana` | GI 的 `FinalMP` |
| `Attack` | `Data.Attack` | GI 的 `FinalAttack` |
| `Defense` | `Data.Defense` | GI 的 `FinalDefense` |

> 先去 `编辑 → 项目设置 → GameplayTags` 把这 6 个 Tag 加进列表，GE 的下拉里才选得到。
> **为什么用 `Add` 不用 `Override`**：新角色 6 个属性的基础值都是 0，`0 + 最终值 = 最终值`，最省事，而且以后重算也不会出怪数。

**第 2 步：重设 `BP_PlayerBase` 的父类**
- 打开 `Content/BP_Player/GamePlay/BP_PlayerBase`
- 工具栏 `文件 → 重设父类（Reparent Blueprint）` → 选 `MyPlayerBase` → 编译 + 保存
- ⚠️ 重设后**不要在蓝图里再加 ASC / AttributeSet 组件** —— C++ 的 `AMyPlayerBase` 构造函数已经 `CreateDefaultSubobject` 建好了，蓝图里再建一个就会变成两套，互相打架。

**第 3 步：在 `BP_PlayerBase` 里接「读 GameInstance → 灌属性」**

建议**单独做一个自定义事件**（别把图全塞进 BeginPlay），符合"以后好拆"的原则：

- 新建自定义事件，命名 `InitAttributesFromGameInstance`；在 `Event BeginPlay` 里调它一次
- 事件里的节点链长这样（引脚级）：

```
Event InitAttributesFromGameInstance
│
├─ Get Game Instance ──► Cast To BP_MyGameInstance
│                          └─ 拖出 FinalHP / FinalMP / FinalAttack / FinalDefense 四个引脚
│
└─ Get Ability System Component （Target = Self）     ← "Ability" 类别里的节点，靠 IAbilitySystemInterface 拿
      ├─ Make Effect Context ─────────┐
      └─ Make Outgoing Spec           │
            GameplayEffectClass = GE_InitAttributes_FromGameInstance
            Level = 1.0
            Context = ◄───────────────┘
              │
              ▼（Spec Handle）
      Assign Tag Set By Caller Magnitude ×6      ← 一个串一个，每次改一个 Tag
            Data.Health      ← FinalHP
            Data.MaxHealth   ← FinalHP
            Data.Mana        ← FinalMP
            Data.MaxMana     ← FinalMP
            Data.Attack      ← FinalAttack
            Data.Defense     ← FinalDefense
              │
              ▼
      Apply Gameplay Effect Spec To Self （Target = Self）
```

> 节点名都是引擎自带、**已核实是蓝图可调的**：`Make Effect Context` / `Make Outgoing Spec` / `Assign Tag Set By Caller Magnitude` / `Apply Gameplay Effect Spec To Self`。

> ✅ **不用手动 `InitAbilityActorInfo`**：已核实引擎源码 `UAbilitySystemComponent::InitializeComponent()` 里会自动 `InitAbilityActorInfo(GetOwner(), GetOwner())`，并自动扫描 owner 身上的 `UAttributeSet` 子对象。我们的 `AttributeSet` 正好是同一个 Actor 的子对象 → **自动就注册好了**，蓝图和 C++ 都不用再调。

**第 4 步：验证（做完第 3 步立刻验）**
- PIE 跑一遍，开 `输出日志` 搜有没有 `GE_InitAttributes` 相关的警告/报错。
- 想直接看数值：临时在事件尾接 `Print String` 打印 `AttributeSet → Break Health → Current Value`。
  （✅ 已帮你把 `UPlayerAbilitySystemAttributeSet` 标成 `UCLASS(BlueprintType)`，这次整编后蓝图里就能直接拖出 `AttributeSet` 引脚；`Health` 是 `GameplayAttributeData` 结构，拖出来用 `Break` 取 `CurrentValue`。这一步和第 0 步整编一起生效。）
- 期望：数值 = 觉醒/选职业流程算出的 `FinalHP` 等。
- **如果全是 0**：先确认 `BP_MyGameInstance` 的 `Final*` 在这段代码执行**之前**就填好了（时序反了就会读到 0）。

> ⚠️ **下一个坑预告**：`GetGameplayAttributeValueChangeDelegate`（属性变化委托）已核实**不是蓝图可调**的（纯 C++ 接口）。所以改 `W_StatsPanel` 时不能直接在蓝图里 Bind 它，到时候有两条路：① 在 C++ 的 `AMyPlayerBase` 上加 `UFUNCTION` 代理转发；② 血条改成每帧从 ASC 读值。到那一步再细说。

---

### 3.4 退役 · 零资产（✅ 这一步在资产层面是「零工作量」）

**结论：本项目没有任何资产需要退役。**

- 底稿里写的 `IA_Skill03` **在工程里根本不存在**——【已核实】`Content/BP_Player/增强输入/` 下只有 `IA_BasicAttack` / `IA_Menu` / `IA_PlayerStatsPanel` / `IA_Setting` / `IA_Skill01` / `IA_Skill02` / `IA_Stats` / `IA_Ultimate`，外加 3 个 IMC（`基础` / `角色移动操作` / `角色移动输入`）。`IA_Skill03` 这个资产、以及它在 `基础` IMC 里的映射，**都没有**。
- 所以「3 技能 → 2 技能」在**资产层面是零工作量**：`IA_Skill01` = 共有技能，`IA_Skill02` = 天赋技能，直接沿用即可。
- **想留插槽**：将来要加第 3 个技能，新建一个 `IA_Skill03` 挂进 `基础` IMC 就行，**不需要提前准备**。

---

## 4. 3 技能 → 2 技能：删改映射表（逐个引脚级步骤）

这一节就是「怎么把三槽收成两槽」。

### 4.1 三个 IA 的最终归宿

| 旧 IA | 处置 | 新用途 | 结论 |
|---|---|---|---|
| `IA_Skill01` | **保留、沿用** | **共有攻击技能** | 不动资产本身，只在 IMC 里确认还映射着 |
| `IA_Skill02` | **保留、沿用** | **天赋专属技能** | 不动资产本身，用途改为天赋技能 |
| `IA_Skill03` | **无需退役** | 无 | 【已核实】工程里本来就没有这个资产，`基础` IMC 里也没有它的映射 → 见 **3.4**，这行**可以忽略** |

> **为什么沿用 02 而不是新造一个**：`IA_Skill02` 已经标了「可重绑」，玩家改过/存过的键位历史更可能挂在它上（引擎按 IA 对象存 Key Profile）；**沿用 02 能少制造「键位失效」的问题**，最省事。
> **插槽**：将来想加第 3 个技能，新建一个 `IA_Skill03` 挂进 `基础` IMC 就行，**不需要提前准备**。

### 4.2 面板级操作：`基础`(IMC) —— ✅ 已核实，无需改动

【已核实】`基础` IMC 的映射表**正好就是我们要的那 6 条，里面没有 `IA_Skill03`**，所以这一小节**不用做任何操作**：

- [x] ① `Content/BP_Player/增强输入/基础`（IMC）—— 存在。
- [x] ② 里面**没有** `IA_Skill03` 行（用资产名称表核对过）。
- [x] ③ 映射正好 6 条：`IA_BasicAttack`、`IA_Menu`、`IA_Skill01`、`IA_Skill02`、`IA_Stats`、`IA_Ultimate`。
- [ ] ④ **验证（等 GAS 接好之后再做）**：PIE 里按 `3` 键**不应有任何反应**；按 `1` / `2` / `R` / 左键分别触发共有技能 / 天赋技能 / 大招 / 普攻。

### 4.3 蓝图级操作：把 IA 接到 GAS 的输入标签上

**目标**：按键时不是直接 `PlayMontage`，而是「发一个输入标签 → GAS 找到带该标签的技能 → 激活」。

- [ ] ① 在 `BP_PlayerBase` 里确认已 `Bind Action` 了这 4 个 IA：`IA_BasicAttack`、`IA_Skill01`、`IA_Skill02`、`IA_Ultimate`（`IA_Skill03` 的绑定节点一并摘掉）。
- [ ] ② 每个 `Bind Action` 的 `Triggered`/`Started` 事件里，**删掉旧的直接播动画逻辑**，换成一句「向 ASC 发能力输入」：
      - 若有 C++ 的 `WakingAbilitySystemComponent`：调 `AbilityLocalInputPressed(InputID)` 或按标签查找并 `TryActivateAbility`。
      - **本方案用标签（推荐）**：见 4.4。
- [ ] ③ `IA_BasicAttack` 用 `Started`（按下）+ `Completed`（松手）一对事件——**普攻要支持按住连发**，别用 Tick 监听。
- [ ] ④ 其余三个技能用 `Triggered` 一个事件即可。

### 4.4 输入标签命名（先定死，后面全靠它）

| IA | 输入标签（GameplayTag） | 授予给谁 |
|---|---|---|
| `IA_BasicAttack` | `Input.Attack` | 所有角色 |
| `IA_Skill01` | `Input.Skill.Shared` | 所有角色（共有技能） |
| `IA_Skill02` | `Input.Skill.Talent` | 所有角色（天赋技能，槽位固定） |
| `IA_Ultimate` | `Input.Skill.Ultimate` | 所有角色 |

授予时把输入标签塞进能力规格的**动态标签**，激活时遍历找匹配的 spec：

```cpp
// 授予（示意）
FGameplayAbilitySpec Spec(AbilityClass, /*Level=*/1);
Spec.GetDynamicSpecSourceTags().AddTag(InputTag);   // 例如 Input.Skill.Talent
ASC->GiveAbility(Spec);

// 输入到达时（示意）
for (FGameplayAbilitySpec& S : ASC->GetActivatableAbilities())
    if (S.GetDynamicSpecSourceTags().HasTagExact(InputTag))
        ASC->TryActivateAbility(S.Handle);
```

> **为什么用标签不用枚举 InputID**：天赋技能的内容随天赋变。枚举会把「槽位」和「职业」写死，加天赋就得改代码；标签方案下**天赋侧自己声明「我占哪个输入」**，职业侧完全不需要知道天赋给了什么 —— 这正是两份底稿的「决定 1」。

---

## 5. 天赋专属技能：怎么选、怎么留插槽

### 5.1 【已核实】`DT_Talent` 现状

我扫了 `Content/Data/DT_Talent.uasset` 的二进制字符串，能确认：

- 行名是 **`Talent_01` ~ `Talent_07`，共 7 行**。
- 行结构 `ST_Talent` 的字段里含 `Name`、`Description`、`Icon`（贴图）、`ElementType`。
- 引用的贴图：`fire_v1 / wood_v1 / water_v2 / metal_v2 / earth_v1 / omni_v1`，外加失败行的 `awake_fail_runestone`。
- 元素枚举 `E_ElementType` 有 `NewEnumerator0 ~ NewEnumerator6`（7 个值）。
- 部分描述文案（二进制里提取到的）：`近战攻击伤害提升`、`给己方人员回血`、`给予敌人控制`、`亲近金属性 / 木属性 / 水属性`、`水属性元素`。

> ❗ **需编辑器确认**：**哪一行对应哪个元素**（Talent_01 是火还是金……）二进制里读不出精确对应关系。请打开 `DT_Talent`，看 `ElementType` 列和图标，**把「行名 ↔ 元素」抄下来**，后面配表要用。`E_ElementType` 的 `NewEnumerator0` 很可能是「觉醒失败/未觉醒」（没有天赋技能）。

### 5.2 数据驱动的做法（推荐：给 `DT_Talent` 加字段）

**最省事、也最符合你「加一行数据就能加内容」的偏好**：直接给 `ST_Talent` 加一列。

- [ ] ① 打开 `Content/Data/ST_Talent`，Add Variable：
      - `TalentAbilityClass`：类型 `TSoftClassPtr<GameplayAbility>`（**软引用**，见 5.4 为什么用软引用）。
      - （可选）`TalentInputTag`：类型 `GameplayTag`，默认填 `Input.Skill.Talent`；懒得分就写死同一标签也行。
- [ ] ② 打开 `DT_Talent`，给 6 个元素行分别填上对应的 GA 类（`GA_Talent_Fire` 等）；**觉醒失败那行留空**。
- [ ] ③ 角色在 `BP_Awaking` 抽到天赋 / 读档恢复天赋后，做一步「授予天赋技能」：
      ```
      抽到天赋 → 拿到行名 → Get Data Table Row(DT_Talent, 行名)
        → TalentAbilityClass 是否有效？
           有效 → GiveAbility(该类, 输入标签 = Input.Skill.Talent)
           无效 → 不授予（觉醒失败，天赋槽置灰）
      ```
- [ ] ④ **重新觉醒时必须回收**（这是两份底稿都强调的坑）：
      在 `BP_MyGameInstance` 的 `ResetAwakenProgress` 里 `ClearAbility`（把上次授予的天赋技能清掉）再重新授予。
      否则「第二次抽到水」时，Input.Skill.Talent 上挂着两个 spec → 按 `2` **同时触发两个技能**，且日志不报错。

### 5.3 「以后加新天赋/新技能」留插槽（拆解点）

| 想干的事 | 要动什么 | 代码/蓝图改不改 |
|---|---|---|
| 加一个新天赋（新元素） | `E_ElementType` 加一个值 + `DT_Talent` 加一行 + 做一个 `GA_Talent_新` | **不改**（数据驱动） |
| 给某个天赋换成另一个技能 | 改那一行的 `TalentAbilityClass` 指向 | **不改** |
| 天赋技能改成「回血/加防/控制」 | 新做一个 `GA_Talent_*`（内部 Apply 治疗/防御/控制 GE），填到表里 | **不改**（只加资产） |
| 加第 3 个技能槽 | `IA_Skill03` 复出，挂回 `基础` IMC，加 `Input.Skill.3` 标签 | 少量（加一次绑定） |

> **备选方案（更彻底解耦）**：如果不想污染 `DT_Talent`，可以另建一张独立映射表 `DT_TalentAbility`，列 = `[ TalentRowName 或 ElementType → AbilityClass → InputTag → Icon ]`。好处是「天赋数值」和「天赋技能」彻底分开（对应两份底稿里的「一张表管天赋数值、另一套资产管天赋技能」）。**但字段更少，本方案建议先用 5.2 的方案，等技能多到 5、6 个再拆表。**

### 5.4 为什么用**软引用** `TSoftClassPtr`

`DT_Talent` 会在**加载存档时**就被读。如果字段是硬引用（`TSubclassOf`），一读表就会把 `GA_Talent_*` 及其依赖的蒙太奇/特效**全部强制加载**，拖慢读档、增加内存。
软引用（`TSoftClassPtr`）只在**真正授予技能时**才加载那个类 —— 这就是「以后技能变多也不拖累加载」的关键。

> **【需编辑器确认】**：蓝图里 `Data Table` 的软引用字段是否好填（5.3 里 `TSoftClassPtr` 在蓝图 DataTable 里可以选类，但需确认 `ST_Talent` 已重写为 Blueprint 可编辑类型）。若发现蓝图填不进，就退回 5.3 的「独立映射表」方案，或把字段放 C++ 结构体里。

---

## 6. 大招（统一版）：斩杀全场半血以下

### 6.1 效果定义

- **触发**：按 `R`（`IA_Ultimate`）→ `GA_Ultimate`。
- **条件**：进入大招时，遍历全场角色，凡是「当前血量 < 最大血量的 50%」的，**直接斩杀（血量归 0）**。
- **开关**：一个布尔「**是否把队友也算进斩杀范围**」——默认关（只斩敌人），可开（连半血队友一起斩）。
- **职业无关**：所有职业共用这一个 `GA_Ultimate`。

### 6.2 开关放哪（三处候选，给出推荐）

| 放哪 | 优点 | 缺点 | 建议 |
|---|---|---|---|
| **角色变量**（`BP_PlayerBase.bIncludeAllies`） | 最简单，当场可测 | 不持久化，重开游戏回默认 | **第一版用这个**，够跑通 |
| **存档**（`BP_SaveGame`） | 记得住选择 | 要写存/读档逻辑 | 第二版加 |
| **设置项**（`W_Setting`） | 玩家能在菜单里勾选，最正规 | 要接 UI + 存档 | **推荐最终形态** |

> **推荐路线**：第一版先做**角色变量 + 在大招里读它**；等 UI 那边 `W_Setting` 有空位，再把它挪到设置项并写进存档。这样开关逻辑写一次（都在 `GA_Ultimate` 里读同一个布尔），位置换了也不用改技能。

### 6.3 蓝图节点级思路（`GA_Ultimate` 的 ActivateAbility）

```
ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData)
├─ 1. CommitAbility(Handle, ActorInfo, ActivationInfo)          // 扣蓝 + 进冷却，失败就 EndAbility
├─ 2. PlayMontageAndWait(大招蒙太奇)                            // 播大招动画
├─ 3. WaitGameplayEvent("Event.Ultimate.Slash")                 // 等动画里的"斩击帧"事件（AnimNotify 发）
│        或用 Delay(0.5s) 兜底（第一版可先用 Delay）
├─ 4. 收集目标：
│      数组 A = GetAllActorsOfClass(BP_PlayerBase)   // 含自己 + 队友
│      数组 B = GetAllActorsOfClass(敌人基类/带 State.Character.Enemy 标签的 Actor)
│      Targets = A + B（或用 GetActorsWithTag("State.Character.Combatant") 一步到位）
├─ 5. ForEachLoop(Targets)：
│      ├─ 取该目标的 AttributeSet → 读 Health、MaxHealth
│      ├─ 【半血判定】Health < MaxHealth * 0.5 ？ 否 → Continue
│      ├─ 【队友判定】目标 IsAlly ？（比对 TeamId / 查 State.Team.Player 标签）
│      │     是队友 且 bIncludeAllies == false → Continue（跳过）
│      ├─ 【构造斩杀 GE Spec】
│      │     GE_UltimateExecute + SetByCaller(Data.Health = MaxHealth)  // 直接扣光
│      │     （或 GE 里用 Execution 把目标 Health 设为 0）
│      └─ ApplyGameplayEffectSpecToTarget(Spec, Target)
├─ 6.（可选）给每个被斩目标发 GameplayCue（斩杀特效/音效）
└─ 7. EndAbility(Handle, ActorInfo, ActivationInfo, false, false)
```

**队友判定怎么做（二选一）**：
- **A（简单）**：给玩家和队友一个 `TeamId = 0`，敌人 `TeamId = 1`，大招里比对 `TeamId`。
- **B（更 GAS）**：给队友挂 `State.Team.Ally` 标签，大招里 `HasMatchingGameplayTag` 判断。
> 建议 **A**，因为你现在是单机、队伍结构简单，一个 int 就够；以后有「多阵营/中立怪」再迁到 B。

### 6.4 更「GAS 味」的备选（了解即可，不必第一版做）

严格说，「筛选半血 + 斩杀」更适合写进 `GE_UltimateExecute` 的 **Execution Calculation**（自定义 C++ 的 `UExecCalc_UltimateExecute`）：在里面捕获 `Health`/`MaxHealth`，判断是否 < 50%，是则输出「扣到 0」。好处是**筛选逻辑和数值在同一条 GAS 链路里**，不用蓝图遍历。
**但**：蓝图遍历对单机「几十个 Actor」完全够用，且你能一眼看懂、好调。**所以第一版走 6.3 的蓝图遍历，把 Execution 版留作以后优化。**

### 6.5 冷却 / 消耗

- 大招是「满足条件才放大」的技能，建议：进战斗后才可激活（用 `Activation Blocked Tags` = `State.OutOfCombat`）。
- 冷却直接用 `GE_Cooldown_Ultimate`（Duration GE），蓝耗用 `GE_Cost_Ultimate`（Instant GE，Modifier: Mana，Add，负数）。

---

## 7. 伤害 / 表现层怎么简化（三样东西共用一套流程）

### 7.1 伤害结算：普攻/共有技能/天赋技能共用同一条链

```
命中发生（AnimNotify / 投射物 Overlap）
   → 构造 GE_Damage 的 Spec
        · SetByCaller：Data.DamageMultiplier = 该技能的倍率（普攻 1.0、共有技能 1.5 …）
   → ApplyGameplayEffectSpecToTarget(Spec, 命中目标)
   → UExecCalc_Damage 执行：
        · 捕获攻击方 Attack（Source）
        · 捕获受击方 Defense、DamageReduction（Target）
        · 公式：Max(1, Attack × 倍率 × (1 − 减免率))
   → PostGameplayEffectExecute：扣 Health、clamp、判死亡、广播委托
```

> **为什么「倍率走 SetByCaller」**：这样**一个 `GE_Damage` 就能服务所有技能**，各技能只在 Montage 命中帧传自己的倍率 —— 加技能时不用新建伤害 GE，这是「容易插入新内容」的具体体现。
> **顺手建议**：两份底稿提到的「防御改乘法（`DamageReduction`）」——因为你要加防御类天赋，减法式公式下高防会趋近无敌。**这是可选项，但强烈建议**（改动只在 `UExecCalc_Damage` 一处）。

### 7.2 表现层：Montage + Cue + 已有的 `SC_Master` / `SM_Master`

| 表现 | 走什么 | 说明 |
|---|---|---|
| 技能动画 | `AbilityTask_PlayMontageAndWait` | 一个 Task 同时管「播动画」+「等动画结束」；命中事件用 `WaitGameplayEvent` |
| 特效 | `GameplayCue`（`GameplayCue.Combat.Hit.*` / `GameplayCue.Ultimate.*`） | **不要直接 SpawnEmitter**；Cue 让表现与逻辑解耦，以后换特效不改逻辑 |
| 音效 / 背景音 | 复用项目已有的 `SC_Master` / `SM_Master`（BASS2 风格） | 【需编辑器确认】这两份母版具体接法；方向是把技能音效挂到同一套母版上，别每个技能各起一套 |
| 大招斩杀表现 | `GameplayCue.Ultimate.Execute` | 斩杀瞬间的特效 + 顿帧 + 音效 |

> ⚠️ **坑**：Cue 的标签**必须以 `GameplayCue.` 开头**，否则不触发且无报错。
> ⚠️ **坑**：蒙太奇 AbilityTask 永久挂起 —— 角色的 SkeletalMesh 要开 `AlwaysTickPoseAndRefreshBones`，否则离屏角色停 Tick 会让技能卡住不结束。

### 7.3 冷却 / 消耗也统一

- 冷却 = 一个 Duration GE（**不要用 Tick/Timer 做冷却**，死亡/复活后会乱）。
- 蓝耗 = 一个 Instant GE。
- 这两个也走「一个模板 + 各技能填时长/数值」，别每个技能造一堆重复 GE。

---

## 8. 要同步改的地方

| # | 位置 | 改什么 | 依据 |
|---|---|---|---|
| 1 | `基础`(IMC) | 摘掉 `IA_Skill03` 映射（第 4.2 节） | `docs/键位设置复核.md` **第 4 条**（原文就提醒「等你 GAS 技能表定型一起收」） |
| 2 | `基础`(IMC) | 补勾 `IA_BasicAttack` 的「可重绑」；`IA_Skill02` 保留可重绑（改用途）；**`IA_Menu` 不要勾** | `docs/键位设置复核.md` **第 3 条** |
| 3 | `DT_KeyBind` | 删掉 `IA_Jump` / `IA_PlayerStatsPanel` 那两行无效映射（或改成真在用的 IA），随 GAS 一起收 | `docs/键位设置复核.md` **第 2 条** |
| 4 | `W_StatsPanel` | 属性显示**改成监听 AttributeSet 的委托**，别在初始化前就绑（会全显示 0） | 两份底稿坑 #2 |
| 5 | `IA_Ultimate` | 保持已勾「可重绑」，不动 | — |
| 6 | `BP_MyGameInstance` | `ResetAwakenProgress` 里加「回收天赋技能」一句 | 两份底稿「重觉醒不叠加」 |
| 7 | 暂停菜单键位页 | **不在本方案范围**（已有 `docs/键位设置复核.md` 专门管） | — |

> 第 1、2、3 条**建议一起做**：它们都在「输入/键位」这条线上，一次改完，别分两次动 IMC。

---

## 9. 分阶段落地顺序（每阶段带验收点，可勾选）

### S1 — 前置打通（不碰技能逻辑）
- [ ] 开三个插件、建 C++ 模块、Build.cs 加依赖、编译通过。
- [ ] **验收**：编辑器能开、日志无 GAS 报错。

### S2 — 属性容器 + 初始化桥接
- [ ] 写 `WakingAttributeSet`（C++）+ `GE_InitAttributes_FromGameInstance`。
- [ ] `BP_PlayerBase` 在 `PossessedBy` 时读 `BP_MyGameInstance` 的 `Final*` 灌属性（**只搬运，不再乘系数**）。
- [ ] **验收**：PIE 里打印 `Health/MaxHealth/Attack/Defense` = GameInstance 的 Final 值。

### S3 — 用一个普攻打通全链路（**决策门**）
- [ ] `GA_BasicAttack`：播蒙太奇 → 等命中事件 → `GE_Damage` → 掉血 + Cue。
- [ ] `BP_PlayerBase` 绑定 `IA_BasicAttack` → 按标签激活。
- [ ] **验收**：按左键 → 挥砍 → 目标掉血 → 播特效/音效。
- [ ] ⚠️ **决策门**：这一步若连续卡住、反复试都跑不通，说明卡在概念上，先停下来复盘，别硬推。

### S4 — 输入收口（3 槽 → 2 槽）
- [ ] `基础` IMC 摘掉 `IA_Skill03`；`BP_PlayerBase` 摘掉 03 的绑定。
- [ ] 剩余 IA 接上 `Input.Skill.Shared` / `Input.Skill.Talent` / `Input.Skill.Ultimate`。
- [ ] **验收**：按 `3` 无反应；`1`/`2`/`R` 都有响应（哪怕技能是占位）。

### S5 — 共有技能 + 天赋技能（数据驱动）
- [ ] 做 `GA_SharedAttack`（所有职业共用）。
- [ ] 给 `ST_Talent` 加 `TalentAbilityClass` 字段、填 6 个元素行、`DT_Talent` 配好。
- [ ] 授予/回收逻辑：抽天赋授予、重觉醒回收。
- [ ] 先只做 **2 个元素**（建议：一个攻击向「火」+ 一个功能向「水/木/土」里的一个），验证链路。
- [ ] **验收**：战士抽到火 → 按 `2` 放火系技能；重觉醒换天赋 → **只触发一个**、图标跟着换。

### S6 — 统一大招
- [ ] `GA_Ultimate` + `GE_UltimateExecute` + 「包含队友」开关（先放角色变量）。
- [ ] **验收**：把敌人打到半血 → 按 `R` → 半血敌人**全部秒**；开关打开后，半血队友也被斩。

### S7 — 表现与 UI 收尾
- [ ] 补齐 `GameplayCue`（命中/斩杀）、音效接 `SC_Master`/`SM_Master`。
- [ ] `W_StatsPanel` 接属性委托；技能栏显示 2 技能 + 大招的冷却。
- [ ] 「包含队友」开关挪到 `W_Setting` + 存档（可选）。
- [ ] **验收**：属性面板实时跟随；技能栏冷却正常；设置项里的开关重启游戏后还记得。

---

## 10. 回退 / 备份提醒（你强调的多备份）

### 10.1 改动前先整目录备份

```powershell
# 建议备份到 e:\UE_作品集\_backup\ 下带日期的文件夹
# 例如：e:\UE_作品集\_backup\My_Awaking_Game_2026-10-16_GAS改造前\
```
- [ ] 备份 `Content/BP_Player/`（角色、GameInstance、增强输入全套）
- [ ] 备份 `Content/Data/`（`DT_Talent` / `ST_Talent` / `DT_Class` / `DT_KeyBind`）
- [ ] 备份 `Content/UMG/`（`W_StatsPanel` / `W_PlayerManuWidget` / `W_Setting`）
- [ ] 备份 `Content/BP/`（`BP_Awaking`）
- [ ] 备份 `My_Awaking_Game.uproject`
- [ ] **做 C++ 模块前**：另存一份 `.uproject`（加模块失败时可秒回退）

### 10.2 提交节奏（每阶段一个存档点）

| 阶段 | 提交信息建议 |
|---|---|
| S1 后 | `chore: 启用GAS插件并新建C++模块` |
| S2 后 | `feat: AttributeSet与属性初始化桥接` |
| S3 后 | `feat: 普攻(GA_BasicAttack)打通GAS链路` |
| S4 后 | `refactor: 输入槽 3→2，退役IA_Skill03` |
| S5 后 | `feat: 天赋技能数据驱动(共有/天赋/大招)` |
| S6 后 | `feat: 统一大招斩杀(含队友开关)` |

> 若工程用了 Git：每个阶段结束先 `commit`，**回退时 `git checkout` 到上一个阶段即可**；没 Git 就靠 10.1 的目录备份手工回滚。**S3 是风险最高的一步，务必在 S3 前留好备份。**

---

## 附：踩坑速查（本方案相关，共 8 条）

| # | 坑 | 后果 | 对策 |
|---|---|---|---|
| 1 | 属性初始化后再乘一次天赋系数 | 数值成倍失控 | 只搬运，不重算（第 2.4 节） |
| 2 | UI 在属性初始化前绑定 | 面板全 0 | 初始化完成委托，UI 收到再绑（第 8 节） |
| 3 | 大招遍历时把队友也算了 | 误斩队友 | 「包含队友」开关，默认关（第 6.2/6.3 节） |
| 4 | 重觉醒不回收天赋技能 | 按 `2` 同时触发两个技能，且不报错 | `ResetAwakenProgress` 里回收（第 5.2 节） |
| 5 | `GameplayCue.` 前缀写错 | 特效不触发、无报错 | 强制前缀（第 7.2 节） |
| 6 | 用 Tick/Timer 做冷却 | 死亡/复活后冷却乱 | 冷却 = Duration GE（第 7.3 节） |
| 7 | 蒙太奇 Task 永久挂起 | 技能卡住不结束 | SkeletalMesh 开 `AlwaysTickPoseAndRefreshBones`（第 7.2 节） |
| 8 | 天赋技能不参与互斥标签 | 边放技能边普攻 | GA 基类统一配 `Activation Blocked Tags` |

---

## 附：本方案与两份底稿的口径差异（免得你以为照抄）

| 项 | 两份底稿 | 本方案 |
|---|---|---|
| 技能数量 | 3 技能 + 大招（职业基座 5 个） | **1 共有技能 + 1 天赋技能 + 1 统一大招** |
| 大招 | 各职业不同 | **统一斩杀版 + 队友开关** |
| 天赋技能槽 | 2 个（Q/E） | **1 个（占 `IA_Skill02`）** |
| 职业差异来源 | 职业各有一套 5 技能 | **职业无关；差异靠天赋技能** |
| `AbilitySet` | 强烈推荐 | 第一版可省，目录先留好（第 3.2 节注） |
