# Boss 血条 UI —— 搭建步骤

> 目标：屏幕上方常驻一条 Boss 血条，玩家随时能看到 Boss 还剩多少血（2000 满血）。
> 逻辑全部在蓝图 / UMG，**不用改 C++**——C++ 那边已经准备好了三个只读函数：
> `Get Health`、`Get Max Health`、`Get Health Percent`（都在 `AMyBossCharacter` 上，蓝图里直接能调）。

---

## 〇、先看懂整体链路（30 秒版）

```
Player_PC  BeginPlay
  → Create Widget（W_BossHealthBar）
  → Add to Viewport              ← 只建一次，之后一直挂着
  → 存进变量 WB_BossHealthBar（方便以后想手动隐藏）

W_BossHealthBar  Event Construct（只跑一次）
  → Bind Boss
      ├─ 场景里有 MyBossCharacter → 存进 BossActor + Set Visibility(Self = Visible)
      └─ 场景里没有（觉醒图/主菜单）→ Set Visibility(Self = Collapsed)   ← 只在有 Boss 的关卡出现

W_BossHealthBar  Event Tick（每帧）
  → Is Valid(BossActor)？False → 直接 Return（什么都不做）
  → True → Is Dead？
      ├─ True  → Set Visibility(Self = Collapsed)
      └─ False → Set Percent（Get Health Percent）
               → Set Text（"当前 / 最大"）
```

为什么这么设计：

- **只建一次**：UI 归 `Player_PC` 管（工程约定），不在控件自己的 Construct 里建自己（那是死循环）。
- **绑定只做一次**：Boss 是关卡里摆好的，Construct 的时候就能搜到；不再每帧全场搜。
- **没有 Boss 就自动隐藏**：不用在 `Player_PC` 里写"关卡名判断"，任何地图都能用。
- **不用监听属性变化事件**：血条就一个数值，每帧读一次最省事，也不会漏事件。
- **不挡鼠标**：血条设成 `Self Hit Test Invisible`，玩家点大招弹窗、点技能都不会被它挡住。

---

## 一、新建控件 `W_BossHealthBar`

1. 内容浏览器进 `Content/UMG`（和 `W_StatsPanel`、`W_UltimateConfirm` 放一起）。
2. 右键 → **User Interface → Widget Blueprint**，选 **User Widget**，命名 `W_BossHealthBar`。
3. 打开设计器，先把根 Canvas Panel 的尺寸调成铺满（默认就是）。

### 层级这样搭

```
Canvas Panel
└── Vertical Box          （命名 VB_Main）
      ├── Text            （命名 Txt_BossName）  文字 = "深渊守卫" 或你想要的 Boss 名
      └── Overlay          （命名 OV_Health）
            ├── Border     （底框，深色，稍微比进度条大一圈，做出"槽"的感觉）
            └── Progress Bar（命名 PB_BossHealth）
            └── Text       （命名 Txt_BossHealth）  居中显示 "2000 / 2000"
```

### 摆放位置（关键）

选中 `VB_Main`，在细节面板的 **Slot (Canvas Panel Slot)** 里设：

| 项 | 值 |
| --- | --- |
| Anchors | 顶部居中（Preset 里选最上面中间那个） |
| Alignment | X = 0.5，Y = 0 |
| Position Y | 40（离屏幕上边留点空） |
| Size X | 800 |
| Size Y | 自动（勾 Auto Size 或给 70） |

> 想让血条跟着屏幕宽度自适应：Anchors 拉成"顶部横向拉伸"（X 从 0 到 1），
> 再给左右各留 100 的偏移。上面这套固定 800 宽是最省事、最不会出错的。

### 各个控件怎么调

| 控件 | 设置 |
| --- | --- |
| `Txt_BossName` | 字号 22~26，白色，居中；不需要绑定任何东西，文字直接在设计器里写 |
| `PB_BossHealth` | **Percent = 1.0**（满血）；Fill Color 先给个红色或暗红；不需要勾 Is Variable 以外的选项 |
| `Txt_BossHealth` | 字号 16，白色带一点描边；放在 Overlay 里就是压在进度条中间，居中对齐 |
| 整个 Widget 根节点 | **Visibility = Self Hit Test Invisible**（这样它不会吃鼠标点击） |

> ⚠️ 别把 `PB_BossHealth` 的 Percent 设成 100。UE 这里要的是 **0~1 的小数**，
> 填 100 会直接显示满格、再也不动，排查起来很浪费时间。

---

## 二、控件里的变量和逻辑

打开 `W_BossHealthBar` 的 **Graph**。

### (a) 一个变量

| 名称 | 类型 | 默认值 | 用途 |
| --- | --- | --- | --- |
| `BossActor` | **My Boss Character**（Object Reference） | 空（None） | 缓存当前这个 Boss，避免每帧全场搜 |

> 类型直接选 `My Boss Character`（C++ 类），不要存成 Actor 再每次 Cast。
> `BP_Boss` 是它的子类，能直接装进来。

### (b) 自定义事件 `Bind Boss`（无参数）

```
（已经绑过就跳过：Branch（Is Valid（BossActor））→ True 直接 Return）

Get All Actors Of Class（Actor Class = My Boss Character）
  → Get（Index = 0）
  → Is Valid？
      ├─ False → Set Visibility（Target = Self，In Visibility = Collapsed）→ 结束
      │          ↑ 没有 Boss 的关卡（觉醒图、主菜单）就靠这一句自动隐藏
      └─ True  → Set BossActor = Get 的结果
                → Set Visibility（Target = Self，In Visibility = Visible）
```

> ⚠️ **`Is Valid?` 两个执行引脚最容易接反**：True（有效）在节点右边上方，False（无效）在正下方。
> 接反后的表现非常典型——**有 Boss 的战斗关卡反而看不到血条，没 Boss 的觉醒图倒显示一个满血条**。
> 排查时先看这里。

> 用 `My Boss Character` 这个**父类**去搜，`BP_Boss` 子类也能被搜到。
> 场景里只放了一个 Boss，所以取第 0 个就够；以后有多个 Boss 再按距离挑最近的。
>
> ⚠️ 这句 `Set Visibility(Self)` 一定要绑在 **Self（整个控件）** 上，
> 不要绑在 `Txt_BossName` / `PB_BossHealth` 这种子控件上——那样整条血条还是可见的。
>
> ⚠️ 没有 Boss 的时候要 **直接结束**，不要再往下走 `Set Percent` / `Get Health Percent`，
> 否则每帧都会在 Output Log 刷 `Accessed None`。

### (c) Event Tick（每帧刷新）

```
Event Construct → 调「Bind Boss」（只绑一次）

Event Tick
→ Branch（Is Valid（BossActor））
    False → Return（没绑上就不刷新，也不要再每帧去搜）
    True  →
        → Branch（BossActor → Is Dead）
            True  → Set Visibility（Target = Self，Collapsed）→ Return
            False →
                → Set Percent（PB_BossHealth，In Percent = BossActor → Get Health Percent）
                → Format Text（"{0} / {1}"，0 = BossActor → Get Health 取整，1 = Get Max Health 取整）
                     → Set Text（Txt_BossHealth，Text = Format 的结果）
```

具体节点连法（照着拼）：

| 步骤 | 节点 | 连线 |
| --- | --- | --- |
| 0 | `Event Construct` | → `Bind Boss` |
| 1 | `Event Tick` | 直接接 Branch |
| 2 | `Is Valid`（BossActor） | 拖 BossActor 进 Is Valid 的 Input Object |
| 3 | 第一次 Branch | True → Is Dead 分支；False → `Return`（直接结束，什么都不做） |
| 4 | `Is Dead`（拖 BossActor 出来搜 "Is Dead"） | True → `Set Visibility(Self, Collapsed)`；False → 刷新 |
| 5 | `Set Percent` | Target = `PB_BossHealth`；In Percent = `Get Health Percent`（Target = BossActor） |
| 6 | `Get Health` / `Get Max Health` | Target = BossActor |
| 7 | `To Text (Integer)` | 两个浮点先各接一个 **Truncate**（或 To Text (Integer)），避免显示 `1234.000000` |
| 8 | `Format Text` | Format = `{0} / {1}`，参数依次接上面两个文本 |
| 9 | **`Set Text`** | Target = `Txt_BossHealth`，In Text = Format 的结果 |

> ⚠️ 第 9 步一定是 **`Set Text`**，不是 `Set Tool Tip Text`。后者只改鼠标悬停提示，
> 界面上的数字永远不会变——这是最容易踩的坑。
>
> 数值要显示成整数就用 **Truncate** 或 **To Text (Integer)**；直接 To Text 会带一串小数。
> `Get Health Percent` 已经帮你算好 0~1，不用自己除。

### (d)（可选）血少了变红

想更直观，可以在刷新之后加一小段：

```
Get Health Percent
→ < 0.3 → Set Fill Color And Opacity（PB_BossHealth，红色）
→ 否则  → Set Fill Color And Opacity（PB_BossHealth，橙色 / 绿色）
```

> 这是纯表现，做不做都不影响读数。想省事就跳过。

---

## 三、在 `Player_PC` 里创建一次

打开 `Content/BP_Player/GamePlay/Player_PC`。

### (a) 加变量

| 名称 | 类型 | 默认值 |
| --- | --- | --- |
| `WB_BossHealthBar` | `W_BossHealthBar`（Object Reference） | 空 |

### (b) `Event BeginPlay` 里加三句

接在 BeginPlay 已有的逻辑后面（注意：**不要影响**已有的 `W_UltimateConfirm` 创建那段）：

```
Event BeginPlay
  → Create Widget
        Class     = W_BossHealthBar
        Owning Player = Get Player Controller（或 Self）
  → Set WB_BossHealthBar = 返回值
  → Add to Viewport（Target = 返回值，Z Order = 0）
```

> **只在这里建一次**，之后不要再 Create。想临时隐藏血条，就
> `WB_BossHealthBar → Set Visibility（Collapsed）`，不要再建第二个。

> **不用在 `Player_PC` 里判断关卡**：控件自己会在 `Bind Boss` 里检查场景有没有
> `MyBossCharacter`——没有就把自己设成 `Collapsed`，所以觉醒图 / 主菜单天然看不到血条，
> 以后新增战斗地图也不用改这里。

---

## 四、验证（PIE 里怎么确认真的生效）

### 测试 1：血条出现

1. PIE 进 `WarriorMap`。
2. 屏幕上方应该出现：Boss 名字 + 一条满血血条 + "2000 / 2000"。

**预期**：血条是满的（100%），数字是 2000 / 2000。

### 测试 2：打一下会掉

1. 走到 Boss 面前用普攻（一下 100）。
2. 血条应该立刻少一截，数字变 `1900 / 2000` 左右。

**预期**：每刀掉 5% 长度。木属性（300）、土属性 DoT（每秒 250）掉得更快。

### 测试 3：半血变狂暴

1. 把 Boss 打到 1000 血以下。
2. 血条到一半，Boss 开始狂暴（动作变快、中距离技能更频繁）。

**预期**：血条正好在半格附近，没有卡住或跳变。

### 测试 4：死后隐藏

1. 一直打到 Boss 死（或者半血以后直接按大招处决）。
2. 血条应该整条 `Collapsed` 消失，不会留一条空槽挂在屏幕上。

### 测试 5：不挡操作

1. 按大招，弹确认窗口，鼠标去点按钮。

**预期**：能正常点，血条不会抢鼠标。

### 验收清单

- [ ] 进场就能看到 Boss 名字 + 满血 2000 / 2000
- [ ] 打一下数字和长度同步变
- [ ] 半血时数值是 1000 左右
- [ ] Boss 死了血条消失
- [ ] 血条不挡鼠标点击
- [ ] 重开 PIE 不会叠出两条血条

---

## 五、常见问题

| 症状 | 原因 | 怎么修 |
| --- | --- | --- |
| 血条根本不出现 | `Player_PC` 里没 `Add to Viewport`，或 Create 的 Owning Player 传空 | 补上 Add to Viewport；Owning Player 接 `Get Player Controller` |
| 战斗关卡看不到，觉醒图反而显示 | `Is Valid?` 的 True / False 两个执行引脚接反了 | True → Set BossActor + Visible；False → Collapsed |
| 任何图都看不到血条，且搜不到 Boss | `Get All Actors Of Class` 的 **Actor Class 引脚**被接成了 `Get Object Class(BossActor)`；BossActor 此时还是空，类为空 → 永远搜到 0 个 → 走 Collapsed | 断开 `Get Object Class`，把 Actor Class 指定成 **类引用 `My Boss Character`**（C++ 父类；BP_Boss 子类也能搜到） |
| 血条出现但一直是满的（打不掉、Boss 死了也不动） | `BossActor` 没绑上：Tick 里第一次 Branch 的 **False 分支没接 `Bind Boss`**，导致永远卡在"未绑定" | 把 `Bind Boss` 挪到 **Event Construct** 调一次；Tick 的 False 分支只接 Return |
| 数字一直是设计器里的 2000 / 2000，从不变化 | 同上（根本没进刷新分支）；或用了 `Set Tool Tip Text` 而不是 `Set Text` | 先修绑定，再把节点换成 `Set Text` |
| 在觉醒图 / 主菜单也出现血条 | `Bind Boss` 找不到 Boss 时没有隐藏自己 | 在 `Is Valid` 的 False 分支接 `Set Visibility（Self = Collapsed）` |
| 数字是 100 / 100 而不是 2000 | `BP_Boss` 的 Class Defaults 里存过旧的 `Max Health Value = 100`，蓝图值盖掉了 C++ 的 2000 | 打开 `BP_Boss` → Class Defaults → `Boss|Attributes` → 把 `Max Health Value` 改成 **2000** |
| 数字是 0 / 0 | 属性还没初始化就读了（Boss BeginPlay 的灌属性是异步的） | 正常，等一两帧自己就好；要更稳可以在 `Get Max Health <= 0` 时先不刷新 |
| 血条永远是空的 | `PB_BossHealth` 的 Percent 被设成了 0，或 `Get Health Percent` 返回 0 | 检查 Percent 输入；确认 `BossActor` 有效 |
| 数值带一串小数 | 没做 Truncate | 两个浮点各接 `Truncate` 再进 Format Text |
| 血条挡住大招弹窗按钮 | Widget 根节点没设成 `Self Hit Test Invisible` | 改根节点的 Visibility |
| 血条叠了两条 | `Player_PC` 里被调了两次（BeginPlay + 别处），或控件里重复 Add | 只在 BeginPlay 建一次，其余地方只切 Visibility |
| 场景里有好几个 Boss，显示的是别的 | `Get(0)` 取的是任意一个 | 改成"按距离取最近的"，或给血条加一个 `Bind Boss` 参数由外部指定 |
| Boss 死了血条还挂着 | 只判断了 Health，没判断 `Is Dead` | 两个都判，任一成立就 Collapsed |

---

## 六、以后想改（都只动一处）

| 想改成 | 怎么改 |
| --- | --- |
| **血条宽度 / 位置** | 改 `VB_Main` 的 Canvas Slot（Size X / Position Y / Anchors） |
| **Boss 名字** | 设计器里直接改 `Txt_BossName` 的文字 |
| **不显示数字，只要条** | 把 `Txt_BossHealth` 删掉或设 `Collapsed` |
| **血少了自动变红** | 在 Tick 刷新后加 `Get Health Percent` + 比较 + `Set Fill Color And Opacity` |
| **血条带缓动动画** | 用 UMG 动画做 Percent 0→1 的插值，或在 Tick 里用 `FInterp To` 往目标值靠（多一个 float 变量存"当前显示值"） |
| **只在有 Boss 的关卡显示** | 已默认支持：`Bind Boss` 在 Construct 里搜 `MyBossCharacter`，搜不到就把自己 `Collapsed`。想改成"Boss 进战斗才显示"，就把 Hide 条件从"找不到 Boss"换成"没进战斗" |
| **多个 Boss** | `Bind Boss` 改成按距离排序取最近；或者给控件加一个 `BossActor` 公开变量，由 Player_PC 在生成时逐个创建血条 |
| **想放到屏幕正上方、随窗口自适应** | 把 Anchors 改成"顶部横向拉伸"，左右偏移各 100，不再固定 800 宽 |

---

## 七、涉及文件

| 用途 | 路径 |
| --- | --- |
| 血条控件（新建） | `Content/UMG/W_BossHealthBar` |
| 创建 / 挂载血条 | `Content/BP_Player/GamePlay/Player_PC`（`Event BeginPlay`） |
| Boss 数值与只读接口 | `Source/My_Awaking_Game/Public/MyBossCharacter.h`（`Get Health` / `Get Max Health` / `Get Health Percent` / `Is Dead`） |
| Boss 蓝图（要检查 2000） | `Content/.../BP_Boss` |
| 血量默认值在代码里的位置 | `Source/My_Awaking_Game/Public/MyBossCharacter.h` → `MaxHealthValue = 2000.f` |

> 这次只加了 UI，**没有再改 C++**，所以不用重新编译；
> 但如果 `BP_Boss` 里改过 `Max Health Value`，记得那是蓝图值优先，实际以 BP 里看到的为准。
