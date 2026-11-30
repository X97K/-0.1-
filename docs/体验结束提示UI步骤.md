# 「体验结束」提示 UI：设计与搭建步骤（2026-10-25）

> 配套改动：`MyBossCharacter.h/.cpp` 里死亡气息的到点逻辑已经改完了（C++ 侧不用再动）。
> 这份文档只讲**编辑器里要点的步骤**，以及为什么这么设计。

---

## 一、先搞清楚规则（设计意图）

你原本的初衷是「玩家不死，但要有压迫感」。所以现在是这么一套：

| 时间点 | 发生什么 |
|---|---|
| 进战斗关卡 | Boss 把 `GE_DeathAura` 挂到玩家身上，**每 10 秒掉 1% 最大生命，无限持续** |
| 玩家血量 | 有下限 **1**，所以怎么掉都死不了 |
| 第 **180** 秒 | 不处决玩家，改为**弹一个「体验结束」提示**，让玩家自己选 |
| 玩家选「继续击杀」 | 关掉提示，继续打 Boss（气息还在继续掉，压迫感保留） |
| 玩家选「回去重新觉醒」 | 关掉提示 → 加载 `AwakingMap` 重新走觉醒 |
| Boss 被打死 | 气息自动清除（`ClearDeathAura`），压迫结束 |

两个关键开关都在 `BP_Boss` 的 **类默认值 → `Boss|DeathAura`** 分类里：

| 属性 | 默认值 | 说明 |
|---|---|---|
| `Death Aura Timeout` | `180` | 多少秒算体验结束 |
| `b Execute Player On Aura Timeout` | **不勾** | 不勾 = 只弹提示；勾上 = 回到老行为（到点直接处决） |

> 提醒一句：现在到点**只弹提示、不处决**，那段处决代码还在，被上面那个勾挡着。以后想恢复「180 秒不打死就死」，勾一下就行，不用改代码。

---

## 二、C++ 已经做完的部分（你可以不用管）

| 做了什么 | 在哪 |
|---|---|
| 新增开关 `bExecutePlayerOnAuraTimeout`（默认 false） | [MyBossCharacter.h](file:///c:/UE_Projects/My_Awaking_Game/Source/My_Awaking_Game/Public/MyBossCharacter.h#L100-L105) |
| 新增可配置时长 `DeathAuraTimeout = 180` | 同上 L107-L113 |
| 新增蓝图事件 **`OnDeathAuraExpired`**（到点就喊一声） | 同上 L115-L120 |
| 到点逻辑改成「默认只喊事件，不处决」 | [MyBossCharacter.cpp](file:///c:/UE_Projects/My_Awaking_Game/Source/My_Awaking_Game/Private/MyBossCharacter.cpp#L695-L729) |

已经整编过了，**不用再编译 C++**。你要做的只有一件事：在蓝图里把 `OnDeathAuraExpired` 这个事件接成弹 UI。

---

## 三、建控件 `W_ExperienceEnd`

### 3.1 新建

`Content/UMG` 右键 → 用户界面 → 控件蓝图 → **User Widget**，命名 `W_ExperienceEnd`。

### 3.2 层级（照着摆）

```
Canvas Panel（根）
└── Border  Bg_Mask            ← 铺满全屏的半透明黑，挡一下后面的画面
    └── Vertical Box  VB_Content   ← 居中
        ├── Text Block  Txt_Title        "体验结束"
        ├── Text Block  Txt_Body         "死亡气息已笼罩了 180 秒……"
        ├── Text Block  Txt_Hint         "你可以继续击杀它，也可以回觉醒之地重新选择天赋"
        └── Horizontal Box  HB_Buttons
            ├── Button  Btn_Continue    里面放 Text Block "继续击杀"
            └── Button  Btn_Restart    里面放 Text Block "回去重新觉醒"
```

### 3.3 几个属性怎么设

| 控件 | 属性 | 值 |
|---|---|---|
| `Bg_Mask` | Anchors | 铺满（四条锚点都拉到 0/1） |
| `Bg_Mask` | Brush Color | 黑，**A = 0.65**（别全黑，让玩家还看得见 Boss） |
| `VB_Content` | 对齐 | 屏幕正中；`Padding` 给点余量 |
| `Txt_Title` | 字号 | 48 左右，加粗 |
| `Txt_Body` / `Txt_Hint` | 字号 | 20~24 |
| `Btn_Continue` / `Btn_Restart` | 尺寸 | 宽 220 × 高 64，两个之间留间距 |
| 根 Canvas | Visibility | **Visible**（要能点到按钮） |

> 别在 `Bg_Mask` 上开 `Visible` 以外的特殊设置就行；关键是**根控件不能是 Self Hit Test Invisible**，否则按钮点不动。

### 3.4 控件自己的变量（勾 Is Variable）

| 变量名 | 类型 | 用途 |
|---|---|---|
| `Btn_Continue` | Button（对象引用） | 「继续击杀」按钮 |
| `Btn_Restart` | Button（对象引用） | 「回去重新觉醒」按钮 |

> 只需要这两个。控件**不存任何数据**，也不自己判断逻辑——按项目约定，所有决策归 `Player_PC`。

### 3.5 按钮怎么接到 Player_PC

两个按钮的点击事件都做同一件事：**把请求交给拥有它的 `Player_PC`**。

```
Event Construct
├── Btn_Continue → On Clicked（绑定到自定义事件 HandleContinueClicked）
└── Btn_Restart  → On Clicked（绑定到自定义事件 HandleRestartClicked）

HandleContinueClicked（自定义事件）
→ Get Owning Player
→ Cast To Player_PC
→ 调 Player_PC 的 HandleExperienceEndContinue

HandleRestartClicked（自定义事件）
→ Get Owning Player
→ Cast To Player_PC
→ 调 Player_PC 的 HandleExperienceEndRestart
```

> 用 `Get Owning Player` 而不是 `Get Player Character`，因为 `Player_PC` 是 PlayerController 子类。
> 两个 `Cast To Player_PC` 后面都接 `Is Valid` 判断一下更稳（空指针不会报错，但会静默不响应）。

---

## 四、`Player_PC` 里加 4 样东西

按现有约定，**UI 的创建和开关都归 `Player_PC`**，`BP_PlayerBase` 和信息栏都不要碰。

### 4.1 先认一下现有的东西（按你导出的 `Player_PC` 更正）

上一版我写的「接着 StatsWidget / BossHealthBar 那串 Create Widget」跟实际界面对不上，这里按你导出的文本更正：

| 你说的东西 | 实际是什么 | 真实名字 |
|---|---|---|
| 属性面板 `W_StatsPanel` | **变量**（不是函数） | `StatsWidget` —— 确实存在，只是变量列表里不在最上面 |
| Boss 血条 | **变量 + 函数** | 变量 `WB_BossHealthBar`；函数 `Boss HP Bar UI` |
| 技能栏 | **变量 + 函数** | 变量 `SkillBarWidget`；函数 `ShowSkillBar` |
| 大招确认弹窗 | **变量 + 函数** | 变量 `WB_UltimateConfirm`；函数 `Ultimate UI` |
| 体验结束提示 | **变量（你已经建好了）** | `ExperienceEndWidget` |

关键差别：**这些 UI 都不是在 `BeginPlay` 里直接 `Create Widget` 的。** BeginPlay 只负责「依次调用函数」，每个函数内部自己 `Create Widget`。你导出的 BeginPlay 就是这四步：

```
Event BeginPlay
→ Add Mapping Context
→ 调用函数 `Ultimate UI`        （大招确认弹窗）
→ 调用函数 `Boss HP Bar UI`     （Boss 血条）
→ 调用函数 `ShowSkillBar`       （技能栏）
```

> 之所以看起来"找不到"，是因为你在 BeginPlay 里搜 `Create Widget` 节点搜不到——它们都藏在上面三个函数的图表里。

### 4.2 照同样的方式加「体验结束」

你现在的自定义事件 **`Show Continue Game UI`** 里已经做了这一段：

```
Create Widget (Class = W_ExperienceEnd, Owning Player = self)
→ Set ExperienceEndWidget
→ Add To Viewport
→ Set Visibility
```

**内容是对的，但它是自定义事件，目前没有任何地方调用它**，所以游戏里不会生效。两种改法选一种：

**做法 A（推荐，和现有三个 UI 完全一致）：改成函数**

1. 新建函数，命名 `Experience End UI`
2. 把 `Show Continue Game UI` 里那 4 个节点复制进新函数
3. 删掉原来的自定义事件 `Show Continue Game UI`
4. 回到 `Event BeginPlay`，在 `ShowSkillBar` 后面接一个新节点：**调用函数 `Experience End UI`**

**做法 B（最省事）：留着自定义事件，在 BeginPlay 里调一次**

```
Event BeginPlay
→ ... → ShowSkillBar
→ 调用 `Show Continue Game UI`（自定义事件）
```

不管走哪种，两个参数别忘：

| 节点 | 设什么 |
|---|---|
| `Add To Viewport` | `ZOrder = 50`（盖在技能栏、血条上面） |
| `Set Visibility` | **`Collapsed`**（建好先藏起来，别一开局就挡住玩家） |

> **为什么开局就建、而不是弹的时候建**：
> 和 `WB_UltimateConfirm` 一个道理——在显示逻辑里反复 `Create Widget` 容易空指针、重复创建。一次性建好，后面只切 Visibility，最省心。

### 4.3 四个函数

> 函数名可以带空格（跟你现有的 `Show Ultimate Choice` 一个风格），这里为了好认写成驼峰，叫什么不影响功能。

**① `ShowExperienceEndPrompt`（显示提示）**

```
Is Valid (ExperienceEndWidget)?
 ├─ 否 → 什么都不做，直接 return（正常不会空，空说明 4.2 那步没接上）
 └─ 是 → Set Visibility = Visible
→ Set Input Mode = Game and UI
→ Show Mouse Cursor = true
```

**② `HideExperienceEndPrompt`（关掉提示）**

```
Is Valid (ExperienceEndWidget)?
→ Set Visibility = Collapsed
→ Set Input Mode = Game Only
→ Show Mouse Cursor = false
```

**③ `HandleExperienceEndContinue`（玩家选了继续打）**

```
→ HideExperienceEndPrompt
（不做别的。气息继续掉血，压迫感保留）
```

**④ `HandleExperienceEndRestart`（玩家选了重新觉醒）**

```
→ HideExperienceEndPrompt
→ Open Level (Level Name = "AwakingMap")
```

> 要不要顺便清空觉醒数据？
> **最省事：不用清。** 觉醒流程本身会重新写入 `FinalHP / FinalMP / FinalAttack / FinalDefense` 和两个技能类，旧值会被覆盖。
> 如果你发现回去后属性还是上一局的（说明觉醒流程某一步没写），再补这一段：
> `Get Game Instance → Cast To MyAwakeningGameInstance → 把上面 4 个数值重置为 100、两个技能类置空`。

### 4.4 关于输入模式，有个坑先说明

- 用 **`Game and UI`**：玩家还能走动、还能打，只是鼠标出来了。推荐，因为「体验结束」不是暂停游戏。
- 如果用 **`UI Only`**：玩家会被冻住，只能点按钮。想要「先停下再选」的仪式感再选这个。
- **无论选哪个，关提示时一定要恢复 `Game Only` + 隐藏鼠标**，不然会一直卡着鼠标指针。

---

## 五、`BP_Boss` 里接事件（这一步连上就通了）

打开 `BP_Boss` → 事件图表 → 右键搜 **`OnDeathAuraExpired`**（红色事件节点，来自 C++）→ 放下来：

```
Event OnDeathAuraExpired                （白色执行口）
→ Get Player Controller (Player Index = 0) 的 Return Value
   └─ 接到 Cast To Player_PC 的 Object（数据口）
→ Cast To Player_PC
   ├─ then（右侧执行口）  → 执行线接到 ShowExperienceEndPrompt 的左侧执行口
   │                        Target 接 Cast 的 As Player PC（蓝线）
   └─ Cast Failed         → 留空不接
```

**`Is Valid` 不需要接**（上一版写多了）：

- `Cast To` 本身就带两个执行输出：**`then` = 转换成功**、**`Cast Failed` = 转换失败并停下**。
- 能走到 `then` 分支的 `As Player PC` **一定不是空**，再套一个 `Is Valid` 属于重复判断。
- `Is Valid` 只有在这种场景才需要：手里拿着一个「可能为空的变量」，比如之前用 `Get All Actors Of Class` 取回来的引用，没有 Cast 帮你挡空。

> 这个事件是 C++ 里的 `BlueprintImplementableEvent`，**只在 `BP_Boss` 里接**。
> 不接也能跑（只是到点什么都不弹），所以这步漏了不会报错，只会「没反应」——验收时留意日志里有没有 `[气息] 到点（180 秒）：体验结束，等待玩家选择`。

---

## 六、可选但建议的三步小补丁

### 6.1 Boss 死了自动收掉提示

如果玩家弹着提示不管，又把 Boss 打死了，提示会一直挂在屏幕上。补一句：

```
BP_Boss 的 Event OnBossDied
→ Get Player Controller → Cast To Player_PC → HideExperienceEndPrompt
```

> `OnBossDied` 也是 C++ 已有的蓝图事件（`Boss|Death` 分类）。

### 6.2 提示里显示「已经撑了多久」

`Txt_Body` 现在是死文案。想做倒数/计时，最省事的做法是在 `Player_PC` 里加一个 `ExperienceEndStartTime`，显示时算一下；**不建议**为此改 C++。

### 6.3 别让提示重复弹

`OnDeathAuraExpired` 只会在 180 秒到点触发一次（定时器 `SetTimer(..., false)`），不会重复。放心。

---

## 七、验收清单

| 检查项 | 怎么验 |
|---|---|
| 气息正常挂上 | 开局日志有 `[气息]` 相关输出；玩家血条每 10 秒掉一点 |
| 到点弹提示 | 把 `Death Aura Timeout` 临时改成 `10` 试，省得等 180 秒 |
| 玩家没死 | 到点后血条还在，最低停 1 点，角色正常能动 |
| 「继续击杀」按钮有效 | 点了提示消失，能继续走、继续打；鼠标指针收回去 |
| 「回去重新觉醒」按钮有效 | 点了加载 `AwakingMap`，觉醒界面能正常走 |
| Boss 死了提示消失 | 弹着提示时把 Boss 打死 → 提示自动收掉（若做了 6.1） |
| 恢复老行为 | 勾上 `bExecutePlayerOnAuraTimeout` → 到点玩家被处决（血掉到 1） |

> **测完记得把 `Death Aura Timeout` 改回 `180`。**

---

## 八、排错表

| 现象 | 原因 | 怎么修 |
|---|---|---|
| 到点什么都不弹 | `BP_Boss` 里没接 `OnDeathAuraExpired` | 按第五节接上；先看日志有没有 `[气息] 到点` |
| 弹了但按钮点不动 | 根控件被设成 `Self Hit Test Invisible`，或 `Bg_Mask` 挡住了 | 根 Canvas 改回 `Visible`；`Bg_Mask` 保证按钮在上层 |
| 点了没反应，无报错 | `Cast To Player_PC` 失败（Owning Player 不是 `Player_PC`） | 确认关卡里用的是 `Player_PC`，不是默认控制器 |
| 关掉提示后鼠标还在 | 只改了 Visibility，没恢复输入模式 | `HideExperienceEndPrompt` 里补 `Game Only` + 隐藏鼠标 |
| 提示弹出来但角色不能动 | 输入模式用了 `UI Only` | 改成 `Game and UI` |
| 提示重复弹好几次 | 自己又在别的地方调了 `Show`；或场上有两个 Boss | 场上有两个 Boss 时血条和气息都会乱，确认关卡里只放一个 `BP_Boss` |
| 到点直接把玩家处决了 | `bExecutePlayerOnAuraTimeout` 被勾上了（可能蓝图旧值） | `BP_Boss` 类默认值里取消勾选 |

---

## 九、以后想加东西，加在哪

| 想加的功能 | 该改哪 |
|---|---|
| 到点改成一封信 / 一段过场动画 | `W_ExperienceEnd` 换成对应控件，`Player_PC` 的函数名不变 |
| 到点之后切换战斗音乐 | `HandleExperienceEndContinue` 里加音频逻辑（BASS2 或音频组件） |
| 提示出现时给 Boss 加个「狂暴」表现 | `OnDeathAuraExpired` 后面接 `ApplyEnrage`（C++ 的 `Boss|Enrage` 函数，自己会把关血量） |
| 改时长（比如 240 秒） | `BP_Boss` 类默认值 `Death Aura Timeout`，不用改代码 |
| 恢复「到点就死」 | 勾 `bExecutePlayerOnAuraTimeout` |
| 多人时给每个玩家都挂气息 | 改 C++ 里 `TargetPlayerIndex` 那段的遍历逻辑（目前只挂 0 号玩家） |
