# Boss 行为树 BT_Boss 搭建步骤（固定炮台版）

> 目标：让 `BP_Boss` 变成一台**站在原地、隔着大半张地图往玩家身上砸技能**的炮台。
> 三个阶段的招式全部由 C++ 里的「招式表」决定，你只需要在编辑器里摆 3 个节点。
>
> **C++ 已经全写好了，这份文档不需要写一行代码。**

---

## 零、先搞清楚分工

| 东西 | 在哪 | 你要不要动 |
|---|---|---|
| `AMyBossCharacter` | C++ `MyBossCharacter.h/.cpp` | 不动。属性、阶段判定、招式授予、狂暴、死亡气息、死亡处理全在里面 |
| `UBTTask_BossCastSkill` | C++ `BTTask_BossCastSkill.cpp` | 不动。只是转手喊 Boss「放一个当前阶段能放的招式」 |
| `UBTService_BossPhase` | C++ `BTService_BossPhase.cpp` | 不动。每 0.25 秒刷黑板：**目标玩家 / 距离 / 阶段 / 在不在射程内** |
| `BB_Boss`（黑板） | 编辑器资产 | **你要建 5 个键** |
| `BT_Boss`（行为树） | 编辑器资产 | **你要摆 3 个分支** |
| `BP_Boss`（蓝图） | 编辑器资产 | **你要指 2 个字段、确认 3 个数** |

```
BP_Boss（我是谁、用哪棵树、什么血线进几阶段）
   └ BT_Boss（怎么想：能打到就放招，打不到就走两步）
        └ BB_Boss（想的时候往哪记事：目标是谁、多远、几阶段、在不在射程）
```

---

## 一、BP_Boss 上要配的东西

打开 `Content/BP_Boss/BP_Boss` → 右上角「类默认值」，在细节面板里找：

### 1.1 必须配（不配就不动）

| 分类 | 字段 | 填什么 | 不填的后果 |
|---|---|---|---|
| Pawn | `Auto Possess AI` | **Placed in World or Spawned** | 没有 AIController，行为树启动不了 |
| Pawn | `AI Controller Class` | **AIController**（引擎自带） | 同上 |
| Boss\|AI | `Behavior Tree Asset` | **BT_Boss** | Boss 有属性但不会放招 |

### 1.2 阶段与射程（本次新逻辑的核心）

| 分类 | 字段 | 默认值 | 说明 |
|---|---|---|---|
| Boss\|Phase | `Phase 2 Health Threshold` | **1500** | 血量 ≤ 1500 进二阶段 |
| Boss\|Phase | `Phase 3 Health Threshold` | **800** | 血量 ≤ 800 进三阶段 |
| Boss\|AI | `Attack Range` | **6000** | 射程（厘米）。6000 = 60 米，基本覆盖整张图；想让它偶尔挪两步就调小 |

### 1.3 招式表（一般不用动）

`Boss|Abilities → Phase Ability Slots` 是一个数组，C++ 构造函数已经填好三项：

| 顺序 | 技能类 | 解锁阶段 | 效果 | 冷却 |
|---|---|---|---|---|
| 1 | `MyBossSkillAbility` | 1 | 加速死亡气息：每 1 秒掉 5% 最大生命，持续 5 秒 | 15 秒 |
| 2 | `MyBossSwampAbility` | 2 | 死亡沼泽：玩家身边随机位置放一块区域，预警 1 秒后炸 50 点 | 20 秒 |
| 3 | `MyBossStrikeAbility` | 3 | 死亡凝视：对最近玩家直接打 75 点 | 20 秒 |

> 只要 BP_Boss 里这张表不是空的，就说明默认值继承到了，不用手填。
> 以后加新招式 = 数组里加一项（选技能类 + 填解锁阶段），**不用改行为树**。

### 1.4 顺手确认

| 分类 | 字段 | 建议值 |
|---|---|---|
| Boss\|Attributes | `Max Health Value` | 2000（阶段血线是按这个数定的，改上限要一起改血线） |
| Boss\|Enrage | `Enrage Effect Class` | `GE_BossEnrage` |
| Boss\|DeathAura | `Death Aura Effect Class` | `GE_DeathAura` |

---

## 二、黑板 BB_Boss：建 5 个键（名字一字不差）

双击 `Content/BP_Boss/BB_Boss`，点 **New Key**：

| 键名 | 类型 | 默认值 | 谁写它 | 谁读它 |
|---|---|---|---|---|
| `TargetActor` | **Object → Actor** | None | Service | MoveTo |
| `DistanceToTarget` | **Float** | 0 | Service | （可选）距离判断 |
| `BossPhase` | **Int** | 1 | Service | （可选）阶段分流 |
| `bInRange` | **Bool** | false | Service | **放招分支的 Decorator** |
| `bIsDead` | **Bool** | false | C++ `HandleDeath()` | 死亡分支 |

C++ 里的默认键名：

```cpp
PhaseKeyName          = "BossPhase"
TargetActorKeyName    = "TargetActor"
DistanceKeyName       = "DistanceToTarget"
InRangeKeyName        = "bInRange"
BlackboardDeadKeyName = "bIsDead"
```

> `bInRange` 是这次新增的键，**必须建**，否则放招分支永远不亮。
> 类型选错的症状：`TargetActor` 建成别的类 → MoveTo 选不到它；`bInRange` 建成 Int → Bool 装饰器判断失效。

---

## 三、行为树骨架（一共 3 个分支）

```
Root                          ← 挂 Service：Boss 阶段检测
└ Selector                    ← 从上往下试，成功一个就停
   ├ Sequence「已死」（可选）
   │   ├ Decorator：bIsDead Is Set
   │   └ Wait 1.0
   ├ Sequence「远程放招」
   │   ├ Decorator：bInRange Is Set（Observer Aborts = Both）
   │   ├ [Task] Boss 放技能
   │   └ [Task] Wait 0.5 秒（Random Deviation 0.2）
   └ Sequence「挪进射程」
       ├ [Task] MoveTo（TargetActor，Acceptable Radius 5000）
       └ [Task] Wait 0.2 秒
```

三个要点：

1. **没有近战分支了**。Boss 是炮台，贴着玩家也是放技能（招式本身是范围伤害，不挑距离）。
2. **「远程放招」失败会自动落到「挪进射程」**：技能全在冷却时 `ActivateBestAvailableSkill()` 返回 false → Task 返回 Failed → Selector 往下走。
3. **每个分支末尾必须有 Wait**，否则都失败时 Selector 每帧空转、日志刷屏。

> 想保留「贴脸就挥拳」的话，在「远程放招」上面加回一个 `DistanceToTarget ≤ 250` + `Boss 近战普攻` 的分支即可，C++ 里的近战技能和任务都还在。

---

## 四、逐个节点怎么配

### 4.1 Root 挂 Service

1. 选中 `Root` → 细节 → **Service** → `+` → 搜 **`Boss 阶段检测`**（`BTService_BossPhase`）
2. 双击它，确认键名默认值：`BossPhase` / `TargetActor` / `DistanceToTarget` / `bInRange`

`Interval` 在 C++ 里固定 0.25 秒，不用改。

### 4.2 死亡分支（可选，建议加）

1. `Selector` 下加 Sequence，命名 `已死`
2. Decorator → **Blackboard**：

| 字段 | 值 |
|---|---|
| Blackboard Key | `bIsDead` |
| Key Query | **Is Set** |
| Observer Aborts | **Both** |

3. 里面放一个 **Wait** `1.0`

### 4.3 远程放招分支（核心，逐步操作）

> 前提：编辑器已经重新打开过一次（C++ 编译完成），否则任务列表里搜不到 `Boss 放技能`。

**第 1 步：确认根上有一个 Selector**

- 新建的 `BT_Boss` 默认可能是 `Root → Sequence`。
- 如果 `Root` 下面直接是 `Sequence`：右键 `Root` → **Add Composite** → **Selector**，然后把原来的 Sequence 拖到 Selector 下面（或者直接删掉重来）。
- 最终层级必须是：`Root` 下面只有一个 `Selector`。

**第 2 步：在 Selector 下建 Sequence**

1. 左键选中 `Selector`（点一下节点，节点出现高亮边框）
2. **右键** `Selector` 节点 → 菜单里选 **Add Composite** → **Sequence**
3. 新节点会作为子节点出现在 Selector 下面
4. 选中它，按 **F2**（或右侧细节面板的 `Node Name`）把名字改成 `远程放招`

**第 3 步：给这个 Sequence 加 Decorator（判断"够不够得着"）**

1. 选中 `远程放招` 这个 Sequence
2. 看右侧「细节」面板，向下滚到 **Decorators**（装饰器）区域
3. 点该区域右上角的 **`+`** → 在弹出的类列表里搜 `Blackboard` → 选 **Blackboard**（黑板的）
4. 这时 Decorators 下面会多出一行 `Blackboard`，**点这一行选中它**
5. 下方会出现 **Decorator Details**，填：

| 字段 | 值 |
|---|---|
| Blackboard Key | `bInRange` |
| Key Query | **Is Set** |
| Key Type | 自动识别成 Bool，不用改 |
| Observer aborts | **Both** |

> `Observer aborts` 在 Decorator Details 最底部。设成 `Both` = 这个条件一变就立刻重新判断，Boss 才不会卡在某个分支里。

**第 4 步：加 Task「Boss 放技能」**

1. **右键** `远程放招` 这个 **Sequence 节点本身**（不是右键 Decorator，也不是右键空白处）
2. 菜单里选 **Add Task**
3. 弹出的搜索框里输入 `Boss`（或 `放技能`）
4. 结果里会在 **Tasks** 分类下出现 **`Boss 放技能`**，点它
5. 这个 Task 就挂在 Sequence 下面了

**第 5 步：这个 Task 里填什么**

双击刚加的 `Boss 放技能` 节点，右侧细节面板只有两项：

| 字段 | 填什么 |
|---|---|
| Node Name | `Boss 放技能`（显示名，可改可不改） |
| Description | 不用填 |

**没有别的东西要填**。放哪个技能完全由 C++ 决定（按阶段 + 冷却挑），行为树只负责"喊一声"。

**第 6 步：加 Wait**

1. 再**右键** `远程放招` 这个 Sequence 节点 → **Add Task**
2. 搜索框输入 `Wait` → 选 **`Wait`**（引擎自带，最简单的那个，不要选 `Wait Blackboard Time`）
3. 双击它，填：

| 字段 | 值 |
|---|---|
| Wait Time | **0.5** |
| Random Deviation | **0.2** |

> `Wait Time` 默认是 5 秒，一定要改。`Random Deviation` 让每次间隔有一点随机抖动，避免动作像节拍器。

**第 7 步：确认顺序**

Sequence 里必须先是 `Boss 放技能`、后是 `Wait`。顺序错了就左键按住节点拖动，拖到目标位置上方松开：

```
远程放招（Sequence，带 bInRange 装饰器）
├── Boss 放技能
└── Wait (0.5 ± 0.2)
```

> 放技能失败（全在冷却）→ 这个 Sequence 直接失败 → Selector 往下走「挪进射程」。
> 所以两个分支之间不用写任何冷却判断。

### 4.4 挪进射程分支（逐步操作）

**第 1 步：建 Sequence**

1. 选中 `Selector` → 右键 → **Add Composite** → **Sequence**
2. 按 **F2** 改名 `挪进射程`
3. 这个分支**不需要 Decorator**（它排在最后，前面的都失败才轮到它）

**第 2 步：加 Move To**

1. **右键** `挪进射程` 这个 Sequence → **Add Task**
2. 搜索框输入 `Move To`
3. 选 **`Move To`**（类名 `BTTask_MoveTo`，不要选 `Move Directly Toward`）

**第 3 步：Move To 里填什么**

双击 `Move To`，右侧细节面板：

| 字段 | 值 | 说明 |
|---|---|---|
| Blackboard Key | `TargetActor` | 下拉里选。**下拉里根本没有 `TargetActor`** → 说明黑板键类型不是 Object→Actor，回第二节改 |
| Acceptable Radius | **5000** | 走到离玩家 50 米就停 |
| Observe Blackboard Value | **勾上** | 玩家跑动时自动改目的地 |
| Allow Strafe | **不勾** | Boss 不做侧身平移 |
| Allow Partial Path | 保持默认（不勾） | 目标在导航外时不走半路 |
| Filter Logic / Include Self | 保持默认 | |

> Acceptable Radius 必须比 `Attack Range`（6000）小，Boss 才会停在"差一点够得着"的位置，下一拍立刻切回放招分支，而不是一路挤到玩家脸上。
> 大多数时候玩家在 60 米内，这条分支根本不会被执行 —— 这就是"固定炮台"的效果。

**第 4 步：加 Wait**

1. 右键 `挪进射程` → **Add Task** → 搜 `Wait` → 选 **`Wait`**
2. 双击，填：

| 字段 | 值 |
|---|---|
| Wait Time | **0.2** |
| Random Deviation | **0** |

**第 5 步：确认顺序**

```
挪进射程（Sequence）
├── Move To (TargetActor, 半径 5000, 勾 Observe)
└── Wait (0.2)
```

**第 6 步：保存**

`Ctrl + S` 保存 `BT_Boss`。**行为树改完不保存，PIE 里跑的还是旧的。**

### 4.5 搜不到 `Boss 放技能` 怎么办

按顺序排查：

1. **C++ 没编译**：VS 里先「生成」成功，编辑器开着时编译的，要**重启编辑器**才会注册新任务类
2. **搜错分类**：它不在 `Add Composite` 里，在 **Add Task** → `Tasks` 分类下
3. **关键词**：试 `Boss`、`放技能`、`CastSkill` 三种
4. **模块没加载**：`BT_Boss` 是从别的项目拷过来的？确认项目能正常进编辑器、`My_Awaking_Game` 模块没报编译失败
5. 还不行就看输出日志有没有 `My_Awaking_Game` 模块加载失败的提示

---

## 五、必须注意的 4 个坑

### 坑 1：没有 NavMesh，「挪进射程」不生效

`MoveTo` 依赖导航网格。关卡里要有 **NavMeshBoundsVolume** 罩住战斗区，按 `P` 看地面变绿。
不过因为射程开到 6000，正常情况下这条分支几乎不会被走到，没导航也不影响主要战斗。

### 坑 2：`bInRange` 键没建 / 类型错

Service 写不进去 → 放招分支永远不执行 → Boss 站着不动也不放招，日志里只会看到「行为树在跑」。
**这是改完后最容易踩的坑。**

### 坑 3：Decorator 没开 Observer Aborts

`None` 时：Boss 一旦进入「挪进射程」分支就会一直走到贴脸，不会再切回放招。两个分支都设 **Both**。

### 坑 4：阶段血线按绝对血量，不是百分比

`Phase 2 = 1500`、`Phase 3 = 800` 是**血量数字**。如果你把 `Max Health Value` 改成 3000，记得把这两条也按比例改（比如 2250 / 1200）。

---

## 六、验证步骤

1. **PIE 里看行为**：
   - 玩家站在地图任意位置（60 米内）→ Boss 原地不动，每 1 秒左右抬一次手
   - 血量 1500 以上 → 只放「加速死亡气息」，玩家身上每 1 秒掉 5%
   - 血量降到 1500 以下 → 开始出现「死亡沼泽」红圈，1 秒后炸 50 点
   - 血量降到 800 以下 → 出现「死亡凝视」75 点直伤
2. **看日志**：每招会打一行 `[Boss] 放出阶段 X 招式：类名`
   - 一直不打印 → 招式表为空 / 全在冷却（看 `[Boss] 放技能 -> 失败`）
3. **看屏幕左上角**：`Boss 身体朝向=...` 那一行在跑，说明行为树活着
4. **Gameplay Debugger**：确认 `bInRange` 是 true、`BossPhase` 会随血量从 1 → 2 → 3

---

## 七、以后要加东西，只改哪

| 想做的事 | 改哪里 |
|---|---|
| 调射程（要不要挪） | BP_Boss → `Attack Range`；MoveTo 的 Acceptable Radius 跟着减 1000 |
| 调阶段血线 | BP_Boss → `Phase 2/3 Health Threshold` |
| 改某个招式数值 | 该技能类的 Class Defaults（伤害 / 冷却 / 半径 / 预警时间） |
| 加第四个招式 | C++ 新建技能类（继承 `UMyGameplayAbility`，构造函数填数字）+ BP_Boss 招式表加一项。**行为树不用动** |
| 换沼泽外观 | 建一个 `ABossGroundZone` 的蓝图子类换半透明红色材质，再在 `MyBossSwampAbility` 的 `Zone Class` 指过去 |
| 改成多人锁敌 | 改 `BTService_BossPhase` 取玩家的方式，树不用动 |

---

## 八、验收清单

- [ ] `BP_Boss` 的 `Auto Possess AI` / `AI Controller Class` / `Behavior Tree Asset` 都配了
- [ ] `BB_Boss` 有 `TargetActor` / `DistanceToTarget` / `BossPhase` / `bInRange` / `bIsDead` 五个键，类型正确
- [ ] `BT_Boss` 的 Root 上挂了 `Boss 阶段检测`
- [ ] `远程放招` 分支：`bInRange Is Set` + `Boss 放技能` + Wait
- [ ] `挪进射程` 分支：MoveTo（TargetActor，半径 5000）+ Wait
- [ ] 一阶段：玩家每秒掉 5%（加速气息）持续 5 秒
- [ ] 二阶段：玩家脚边出现区域，1 秒后炸 50 点
- [ ] 三阶段：出现 75 点直伤，并且一二阶段招式仍在放
