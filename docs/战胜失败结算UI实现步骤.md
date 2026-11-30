# 战胜 / 失败 结算 UI 实现步骤

> 对应需求文档第 7 条：「战胜或者失败于 BOSS 后，会有一个 UI 来让玩家选择是否继续游戏
> 或者重新回档到觉醒关卡（AwakingMap）」

---

## 零、先看清楚：有两个"弹出时机"，一个已经给好了，一个要自己做

| 时机 | 由谁触发 | 现在有没有 |
|---|---|---|
| **战胜**（Boss 血量归零） | C++ 的 `OnBossDied` → 蓝图事件 **`Event On Boss Died`** | ✅ 已经有了（你 `BP_Boss` 里能看到这个事件） |
| **失败**（玩家血量归零） | 需要自己判断 | ❌ C++ 没有"玩家死亡"事件，用现成的属性变化广播来做 |

C++ 侧给你的两个钩子（都在 `BP_Boss` 的事件图表里，不用自己加）：

- `Event On Boss Died` —— Boss 血归零时触发（死亡表现也接这里）
- `Event On Boss Enraged` —— 半血狂暴时触发

---

## 一、建结算界面 `W_Settlement`

1. Content Browser → `Content/UMG` 目录右键 → **User Interface → Widget Blueprint** → 命名 `W_Settlement`
2. 根节点用一个 **Canvas Panel**，铺满屏幕，`Anchors` 设成全屏
3. 叠一层半透明黑底（Image，颜色设成黑、`Alpha ≈ 0.7`）—— 作用是挡住后面的战斗画面
4. 放一个 **Text**（结算标题），命名 `T_Result`
5. 放两个 **Button**：
   - `Btn_Continue`（文字"继续游戏"）
   - `Btn_Restart`（文字"重新回档到觉醒关卡"）
6. 选中根 Widget → 右侧细节 → 勾上 **`Is Focusable`**（这样鼠标键盘都能点到按钮）

**可拆解建议**（方便以后加按钮）：
- 标题不要写死文字，做成一个变量 `ResultText`（String 类型，勾上 `Instance Editable`）
  —— 谁弹出这个 UI，谁负责把标题设成"胜利"或"失败"
- 按钮事件里不要直接写 `Open Level` 这种重逻辑，先在 UI 内部抛自定义事件，
  后面要加"看动画 / 结算数据统计 / 存档"都只加在中间，不用拆 UI

---

## 二、在 `W_Settlement` 里做三个自定义事件

打开 `W_Settlement` 的 Event Graph，分别做：

### 1. `SetResult`（可省略，直接暴露变量也行）
把传入的字符串 Set 给 `T_Result`。

### 2. `OnContinueClicked`（继续游戏）
最简单的做法：
- 事件：`Btn_Continue` → `On Clicked` → 自定义事件 `OnContinueClicked`
- `OnContinueClicked` 里：
  - `Remove from Parent`（把结算 UI 关掉）
  - `Set Input Mode Game Only`（把鼠标交还给游戏）
  - 完事（Boss 已经死了，不用暂停游戏）

> **如果"继续游戏"你希望是"重打本关"**（失败的时候会这样想），把上面第一句换成：
> - `Open Level (by Name)` → Name 接 `Get Current Level Name`
>   这样就是原地重开当前关卡

### 3. `OnRestartClicked`（回档到觉醒关卡）—— 这里有个大坑，别漏

**核心思路**：`GameInstance` 是唯一活过"切关卡"的东西，所以回到 `AwakingMap` 之前，
**必须把上次觉醒和选职业算出来的状态全部清掉**，否则玩家一进觉醒图就已经是"觉醒过的状态"，
觉醒石不响应，而且属性会带着上次的加成。

`OnRestartClicked` 里的节点顺序（**顺序很重要**）：

1. `Get Game Instance` → `Cast To BP_MyGameInstance`（拿到你自己那个 GameInstance）
2. 把下面这些**全部清掉**：

   | 变量 | 清成什么 | 为什么要清 |
   |---|---|---|
   | `Selected Talent Ability Class` | `None` | 否则回档后玩家出生就被授上一次的天赋技能 |
   | `FinalHP` | `100` | 属性会带回战斗关卡的加成 |
   | `FinalMP` | `100` | 同上 |
   | `FinalAttack` | `10` | 同上 |
   | `FinalDefense` | `10` | 同上 |
   | `bPendingRestore` | `false` | 别让存读档状态干扰重新开始 |

   > 100 / 100 / 10 / 10 是 C++ 里 `MyAwakingGameInstance.h` 的默认值（也就是"100 滴基础生命"那套），
   > 蓝图的 Set 节点手填这几个数就跟它对齐了。

3. **还要清 `BP_MyGameInstance` 里你自己在觉醒流程 Set 过的那些变量**
   （觉醒状态 / 已抽到的天赋 / 已选职业 之类的蓝图变量）——
   打开 `BP_Awaking` 和 `W_PlayerClass`，把里面所有 `Set` 到 GameInstance 上的变量列一遍，
   在这里挨个清空。**这一步不做，回档就只是"回到觉醒图但已经觉醒过了"**。
4. `Open Level (by Name)` → 填 `AwakingMap`
5. **`Open Level` 必须放在最后一句**：它会立刻切关卡，放在它后面的节点不保证能执行完

---

## 三、把"弹出时机"接上

### A. 战胜 —— 做在 `BP_Boss` 里

打开 `BP_Boss` 的 Event Graph：

```
Event On Boss Died
  → Create Widget (Class = W_Settlement, Owning Player = Get Player Controller (Index 0))
  → Set Result Text = "胜利"              （或调用 SetResult）
  → Add to Viewport
  → Set Input Mode Game and UI            （New Input Mode = Game and UI / Lock Mouse = 不勾）
  → Show Mouse Cursor (true)
```

**小提示**：
- `Create Widget` 的 `Owning Player` 一定要接 `Get Player Controller (0)`，否则按钮点不动
- 「Game and UI」比「UI Only」省事：不用管"焦点"这件事，鼠标点了按钮就走
- 建议顺手在 `On Boss Died` 里加个 `Do Once` 节点，防止意外触发两次弹两个 UI

### B. 失败 —— 做在 `BP_PlayerBase` 里

C++ 没有"玩家死亡"事件，但玩家身上已经有现成的属性变化广播
（就是 `W_StatsPanel` 血条在用的那个 `On Attribute Changed`）。

打开 `BP_PlayerBase` 的 Event Graph：

```
Event BeginPlay
  → Bind Event to On Attribute Changed   （Target = Self）
       Event = 自定义事件 CheckDeath
```

再建自定义事件 `CheckDeath`，里面：

```
CheckDeath（有三个引脚：Attribute / Old Value / New Value）
  1. 判断 Get Max Health > 0        ← 上限是 0 说明属性还没初始化，直接返回，别误判
  2. 判断 Get Health <= 0
  3. 两个都成立 且 没有弹过  →  弹结算 UI（节点跟上面战胜那套一模一样，标题填"失败"）
```

**三个必须注意的点**：

1. ⚠️ **不要只判断 `Get Health <= 0`**：游戏刚 Start 时属性还没灌进去，血量就是 0，
   会在开局瞬间误弹 UI。所以**必须先判断 `Get Max Health > 0`**（上限为 0 = 没初始化）。
2. ⚠️ **要防重入**：`On Attribute Changed` 每掉一次血就广播一次，掉到 0 之后还会继续触发。
   加一个 Bool 变量（比如 `bSettlementShown`）：
   `检查 → 如果已经是 true 就返回 → 弹 UI 前先 Set 成 true`
3. ⚠️ **玩家的 0 血不会自动"死掉"**：C++ 只是把血量钳制在 0，玩家还能继续操作。
   如果你希望失败时玩家不能动，可以在 `CheckDeath` 里加 `Disable Input`
   （`Get Player Controller` → `Disable Input`）；想彻底冻结就加 `Set Game Paused (true)`，
   但那样记得给 `W_Settlement` 勾上 **`Tickable when Paused`**，不然暂停后按钮点不动。

---

## 四、验收清单

- [ ] 打死 Boss → 弹出结算 UI，标题显示"胜利"
- [ ] 点「继续游戏」→ UI 消失，鼠标交还，角色能正常操控
- [ ] 点「重新回档」→ 回到 `AwakingMap`，**血量/攻防是 100/100/10/10**
- [ ] 回档后**觉醒石能重新响应**（说明觉醒状态清干净了）
- [ ] 回档后**能选一个和上次不同的职业**，并且新职业的属性加成是对的
      （这条是"状态有没有清干净"最硬的验证）
- [ ] 在战斗里站着被打到 0 血 → 弹出"失败"UI
- [ ] 游戏刚开始（属性还没灌）→ **不会**误弹 UI

---

## 五、装好之后还能顺手加的东西（可选）

| 想做的事 | 加在哪 |
|---|---|
| 死亡动画 / 惨叫音效 | `BP_Boss` 的 `Event On Boss Died` 里，跟弹 UI 并列 |
| 失败时停掉 Boss 的行动 | `CheckDeath` 里用 `Get All Actors Of Class (BP_Boss)` → 调它的 `Stop Behavior Tree`（或直接让 Boss 停止攻击） |
| 结算 UI 加"读档继续"（不重开） | 项目里已有 `BP_SaveGame`，把 `OnContinueClicked` 换成读档流程即可 |
| Boss 死亡后延迟 2 秒再弹 UI | 弹 UI 前面插一个 `Delay (2.0)` 节点，让死亡动画先播完 |

---

## 六、已知的一个"将来要补"的点

- **失败时的"继续游戏"**：玩家已经 0 血，光关掉 UI 是打不下去的。
  上面给的做法是把它做成「重开当前关卡」。
  如果你想要真正的"原地复活继续打"（回满血、留在原地），那需要在 C++ 里加一个复活接口
  （重置 Health 属性 + 清 `State.Debuff.DeathAura` 标签）。需要的话告诉我，我加在
  `AMyPlayerBase` 上，蓝图直接调。
- **`BP_SaveGame` 现在没存天赋技能类**：如果做"读档继续"，读档后天赋技能不会自动补授。
  要做存档流的话这块得一起补。
