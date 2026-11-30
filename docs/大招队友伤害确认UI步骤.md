# 大招「队友伤害」确认窗口 —— 搭建步骤

> 目标：按大招键时先弹一个窗口，让玩家自己选「这次大招要不要连队友一起打」。
> 选「开启」→ 本次大招把队友也纳入目标；选「取消」→ 照常放大招，只打敌人。
> **3 秒内没做选择 → 自动按「取消」处理**（只打 Boss / 敌人，不开队友伤害）。
> **规则**：队友和 Boss 都按原来的「半血斩杀」规则处理，不给无条件处决。

---

## 〇、先看整体链路

```
按大招键
  → AMyPlayerBase::Input_Ultimate()
  → RequestUltimate()            ← C++ 里留的"蓝图可接管"入口
      ├─ 蓝图没覆写：直接 ActivateUltimate(false)   （老行为，照常玩）
      └─ 蓝图覆写：让 Player_PC 弹出 W_UltimateConfirm + 启动 3 秒倒计时
  → 玩家点按钮（或 3 秒到了自动走"取消"）
      ├─ 开启：Player_PC → Pawn->ActivateUltimate(true)
      └─ 取消 / 超时：Player_PC → Pawn->ActivateUltimate(false)
  → 恢复输入模式
  → 大招结算时 UMyUltimateAbility::ExecuteHit()
      → 读走「本次是否带队友」的标记（读完即清空，只影响这一发）
      → GatherTargets(半径, 是否带队友) → 半血以下的直接斩杀
```

关键设计：
- **标记是"一次性"的**，存在玩家身上，大招结算时取走并清空，不会污染下一次。
- **Boss 不是队友**（Boss 身上没有 `State.Team.Ally` 标签），所以开不开队友伤害，Boss 的结果都不变。
- **自己永远不打自己**（`GatherTargets` 里跳过 Avatar），所以"玩家独存"天然成立。
- **UI 全部在蓝图**：C++ 只提供两个入口函数，UI 的创建与开关按工程约定放在 `Player_PC`。
- **弹窗期间不暂停游戏**：3 秒倒计时必须真实走时；游戏一暂停，定时器和 UMG 动画都会冻住，
  倒计时就不会触发。所以这里用「不暂停 + 3 秒自动结算」换取真实的紧迫感。


---

## 一、代码侧（已改完，编译已通过）

| 文件 | 改了什么 |
| --- | --- |
| `Source/.../Public/MyPlayerBase.h` | 新增 `RequestUltimate()`（BlueprintNativeEvent）、`ActivateUltimate(bool)`、`ConsumeUltimateIncludeAllies()`、成员 `bPendingUltimateIncludeAllies` |
| `Source/.../Private/MyPlayerBase.cpp` | `Input_Ultimate()` 改为调 `RequestUltimate()`；默认实现直接 `ActivateUltimate(false)`；没放出来时清掉标记 |
| `Source/.../Private/MyUltimateAbility.cpp` | `ExecuteHit()` 从玩家身上取走一次性标记，决定本次是否把队友算进目标；并加日志 `[大招] 队友伤害=开/关 | 命中 N 个目标` |

> 蓝图里能直接用的三个东西：
> - 事件 **`Request Ultimate`**（在 `BP_PlayerBase` 的 Event Graph 里右键搜，属于父类的 Native Event）
> - 函数 **`Activate Ultimate`**（参数 `bIncludeAllies`，Bool）
> - 日志过滤 **`[大招]`**

---

## 二、编辑器步骤（3 个蓝图 + 1 个新控件）

### 第 1 步：建确认控件 `W_UltimateConfirm`

1. 内容浏览器进 `Content/UMG`（和 `W_StatsPanel` 放一起）。
2. 右键 → **User Interface → Widget Blueprint**，选 **User Widget**，命名 `W_UltimateConfirm`。
3. 设计器里搭层级（按顺序从上到下就是"从下到上的遮挡顺序"）：

```
Canvas Panel
├── Border  （命名 Mask）
│     铺满全屏；Brush Color = 黑色，Alpha ≈ 0.6
│     Visibility = Visible（要挡住鼠标点击，防止点到游戏）
└── Border  （命名 Panel）
      居中对齐；宽 ≈ 560，高 ≈ 260；背景深灰 / 圆角
      └── Vertical Box
          ├── Text  「是否开启队友伤害？」
          ├── Text  「开启后，本次大招会把队友一起纳入目标。\n队友和 Boss 仍按半血规则处理。」
          ├── Text  （命名 Txt_Countdown）「3 秒后自动选择：只打敌人」
          ├── Horizontal Box
          │   ├── Button（命名 Btn_Yes）
          │   │   └── Text「开启（连队友一起打）」
          │   └── Button（命名 Btn_No）
          │       └── Text「取消（只打敌人）」
```

4. 细节面板把控件根节点的 **Is Focusable 勾上**。
5. （可选）想让倒计时更醒目：给 `Txt_Countdown` 加一个 3 秒的 UMG 动画（1 → 2 → 3），
   或者干脆用一段静态文字，逻辑都靠 `Player_PC` 的定时器，不依赖动画。
6. 打开 **Graph**，接两个按钮事件：

```
Event On Clicked (Btn_Yes)
  → Get Owning Player → Cast To Player_PC
      → 调 Player_PC 的自定义事件「Resolve Ultimate Choice」，参数 = true

Event On Clicked (Btn_No)
  → Get Owning Player → Cast To Player_PC
      → 调「Resolve Ultimate Choice」，参数 = false
```

> 控件只负责"把选择结果交出去"，不自己放大招、不自己管倒计时——
> 按工程约定，UI 的开关、3 秒自动结算、输入模式恢复统一由 `Player_PC` 做，避免两处逻辑打架。

### 第 2 步：`Player_PC` 里加变量和三个事件

打开 `Content/BP_Player/GamePlay/Player_PC`。

**(a) 三个变量**

| 名称 | 类型 | 默认值 | 用途 |
| --- | --- | --- | --- |
| `WB_UltimateConfirm` | `W_UltimateConfirm`（Object Reference） | 空 | 存着这个控件，方便显示/隐藏 |
| `bUltimateChoiceOpen` | Boolean | false | 防止"按钮 + 超时"两个结果同时生效 |
| `UltimateChoiceTimer` | Timer Handle | — | 3 秒倒计时的句柄，手动选择时要清掉 |

**(b) 自定义事件 `Show Ultimate Choice`**（无参数）

```
（防重复：Branch（bUltimateChoiceOpen == true）→ True 直接 Return）

Set bUltimateChoiceOpen = true
→ Set Visibility（WB_UltimateConfirm → Visible）
→ Set Input Mode Game And UI
    Player Controller = Self
    Widget to Focus = WB_UltimateConfirm
→ Set Show Mouse Cursor（true）
→ Set Timer by Event
    Time = 3.0
    Looping = 不勾
    Event = 新建自定义事件「Auto Resolve Ultimate Choice」
    → 把返回的 Timer Handle 存进 UltimateChoiceTimer
```

> 用 **Game And UI** 而不是 UI Only：玩家在选的这 3 秒里还能跑动躲技能。
> 千万别在这里 `Set Game Paused(true)`——**暂停后定时器不走，3 秒永远到不了**。

**(c) 自定义事件 `Auto Resolve Ultimate Choice`**（无参数）

```
→ 调「Resolve Ultimate Choice」，bIncludeAllies = false   （超时 = 只打敌人）
```

**(d) 自定义事件 `Resolve Ultimate Choice`**（参数 `bIncludeAllies : Boolean`）

```
（防重复：Branch（bUltimateChoiceOpen == false）→ True 直接 Return）

Set bUltimateChoiceOpen = false
→ Clear and Invalidate Timer by Handle（UltimateChoiceTimer）
→ Set Visibility（WB_UltimateConfirm → Collapsed）
→ Set Input Mode Game Only
→ Set Show Mouse Cursor（false）
→ Get Controlled Pawn → Cast To MyPlayerBase（或直接 Cast To BP_PlayerBase）
    → 调「Activate Ultimate」（bIncludeAllies = 传进来的参数）
```

> **顺序**：先清计时器 + 关界面 + 恢复输入，最后才调 `Activate Ultimate`。
> 如果界面还开着就放大招，玩家会看到"界面没关但技能已经放出去了"。
>
> **防重复的 `bUltimateChoiceOpen` 很重要**：玩家在最后一刻点按钮的同时 3 秒也到了，
> 两个事件会同时进来。靠这个开关保证只结算一次，不会连放两发大招。

**「只加一次」的做法（推荐）**：在 `Player_PC` 的 `BeginPlay` 里
`Create Widget → Add to Viewport → Set Visibility(Collapsed)` 建好并藏起来，
`Show Ultimate Choice` 里就只做「显示 + 输入模式 + 起定时器」。
这样不会每按一次大招就新建一个控件，也不会重复 Add to Viewport。
（⚠️ 别在控件自己的 Construct 里创建自己，那是死循环。）


### 第 3 步：`BP_PlayerBase` 覆写入口事件

打开 `Content/BP_Player/GamePlay/BP_PlayerBase`，在 **Event Graph** 里：

```
右键 → 搜「Event Request Ultimate」（父类 Native Event）
→ Get Controller → Cast To Player_PC
    → 调「Show Ultimate Choice」
```

> 覆写后，按大招键就不再直接放技能，而是先弹窗。
> 两个职业子类 `BP_PlayerBase_Warrior` / `BP_PlayerBase_Mage` 继承这个行为，不用重复接。
>
> 不想弹窗时：把这段连线删掉，就自动回到 C++ 的默认行为（直接放大招、不带队友伤害）。

### 第 4 步：`BP_GA_Ultimate` 不用改

`B Can Hit Allies` 保持 **不勾**（默认关闭）。
运行时由弹窗的选择临时覆盖这一次，不需要在技能蓝图里开。
如果哪天你想「永久默认带队友伤害」，才去把它勾上。

---

## 三、验证（怎么确认真的生效）

### 测试 1：弹窗 + 3 秒自动选择

1. PIE 进 `WarriorMap`，按大招键。
2. 应该看到：半透明遮罩 + 中间面板 + 「3 秒后自动选择」提示；鼠标能点按钮；
   **Boss 还在动**（没有暂停，这 3 秒是真实的）。
3. **什么都别点**，等 3 秒。

**预期**：
- 3 秒一到，窗口**自动关闭**，大招照常放出（只打敌人）
- Output Log 出现：`[大招] 队友伤害=关 | 命中 N 个目标`
- 关闭后能继续移动、放其他技能（输入模式已恢复）

### 测试 2：手动选择

1. 再按大招，**立刻点「取消」** → 日志 `队友伤害=关`，不用等 3 秒。
2. 再按大招，**立刻点「开启」** → 日志 `队友伤害=开`。
3. Boss 的结果在三次测试里都一样（Boss 不是队友，只看血量是否过线）。


### 测试 3：造一个"队友"来验证（单机目前没有真队友）

1. 在战斗地图里随便放一个 `BP_PlayerBase_Mage`（不接控制器，它就是个站桩 NPC）。
   `AMyPlayerBase::BeginPlay` 会自动给**每个**玩家角色挂 `State.Team.Ally` 标签。
2. 把这个测试队友的 `FinalHP` 调小（比如 10），方便打到半血以下。
3. 先把它打到 ≤50%，再按大招选「开启」。

**预期**：它会和 Boss 一起被斩杀；**你自己不会掉血**（`GatherTargets` 跳过自己）。

### 测试 4：只影响这一次

连续放两发大招：第一发选「开启」，第二发选「取消」。
日志应依次是 `队友伤害=开`、`队友伤害=关`——说明标记用完就清空了。

### 验收清单

- [ ] 按大招弹窗，鼠标可用，Boss 照常活动（不暂停）
- [ ] 3 秒不操作 → 自动关闭并放大招，日志 `队友伤害=关`
- [ ] 「取消」→ 大招立刻放，日志 `队友伤害=关`
- [ ] 「开启」→ 日志 `队友伤害=开`
- [ ] 弹窗关闭后能正常移动 / 放技能
- [ ] 半血以下的队友被斩杀，自己不掉血
- [ ] 在最后一刻点按钮（压着 3 秒）只会放一次大招
- [ ] 连续两次选择，效果不会串

---

## 四、常见问题

| 症状 | 原因 | 怎么修 |
| --- | --- | --- |
| 按大招完全没反应 | `BP_PlayerBase` 里覆写了 `Request Ultimate`，但没连到 `Show Ultimate Choice` | 把事件接上，或删掉覆写回退默认 |
| 弹窗一直不自动关 | 倒计时用了 `Set Game Paused(true)`，暂停会冻住定时器 | 删掉暂停节点，改用 Game And UI 输入模式 |
| 弹窗出来了但大招放不出 | `Resolve Ultimate Choice` 里 Cast 失败（断链），或在 3 秒前就把 Timer 清错了 | 检查 `Cast To Player_PC` / 计时器句柄是否有效 |
| 按钮点不动 | 输入模式没设 / 鼠标光标没开 / 遮罩挡在面板上层 | 用 `Game And UI`、`Show Mouse Cursor = true`、遮罩放层级最下面 |
| 放出了两发大招 | 没做 `bUltimateChoiceOpen` 防重复，按钮和超时同时触发 | 在 `Show` 和 `Resolve` 里加这个 Branch |
| 关闭弹窗后不能移动 | 没设回 `Set Input Mode Game Only` | 补上这个节点 |
| 队友不掉血 | 它没有 ASC，或没有 `State.Team.Ally` 标签，或血量还在 50% 以上 | 用 `BP_PlayerBase` 系做测试；先打到半血以下 |
| 自己反而掉血 | 理论上不会（跳过 Avatar） | 确认大招是在自己身上放的，Avatar 就是自己 |
| 每按一次多一个控件叠着 | `Show` 里每次都 `Create Widget + Add to Viewport` | 改成 `BeginPlay` 建一次，之后只切 Visibility |

---

## 五、以后想改规则（都只需动一处）

| 想改成 | 怎么改 |
| --- | --- |
| **倒计时时长改成 5 秒** | `Show Ultimate Choice` 里 `Set Timer by Event` 的 `Time` 改一下（顺手改 `Txt_Countdown` 文案） |
| **超时 = 开启队友伤害** | `Auto Resolve Ultimate Choice` 里改成调 `Resolve`（true） |
| **开启队友伤害 = 无条件处决所有队友** | `MyUltimateAbility.cpp` 的 `ExecuteHit()`：在 `bIncludeAllies` 为 true 时，对带 Ally 标签的目标直接 `ApplyModToAttribute(Health, Override, 0)`，不走半血判断 |
| **开启后 Boss 也无条件死** | 同上，把无条件处决扩展到所有目标（注意：这会变成"一键清场"，基本没战斗了） |
| **取消 / 超时 = 不放大招** | `Resolve Ultimate Choice` 里改成 `if (bIncludeAllies) 才调 Activate Ultimate`，false 时只关界面 |
| **窗口里显示冷却 / 血量提示** | 在 `W_UltimateConfirm` 里加 Text，构造时读 `Pawn->GetCooldownRemainingForInputTag(Input.Skill.Ultimate)` |
| **改成 "长按大招键才带队友"** | 不用弹窗：`Input_Ultimate` 的触发事件改成 `Started/Completed`，在 Pawn 里按按住时长决定传 true 还是 false |


---

## 六、涉及文件

| 用途 | 路径 |
| --- | --- |
| 玩家入口 / 一次性标记 | `Source/My_Awaking_Game/Private/MyPlayerBase.cpp`、`Public/MyPlayerBase.h` |
| 大招结算读取标记 | `Source/My_Awaking_Game/Private/MyUltimateAbility.cpp` |
| 确认窗口控件（新建） | `Content/UMG/W_UltimateConfirm` |
| UI 开关 / 暂停 / 输入模式 | `Content/BP_Player/GamePlay/Player_PC` |
| 覆写入口事件 | `Content/BP_Player/GamePlay/BP_PlayerBase` |
| 大招技能蓝图 | `Content/BP_Player/动画/动画/BP_GA_Ultimate` |
