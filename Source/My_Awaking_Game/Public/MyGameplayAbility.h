// 所有技能的 C++ 父类（普攻 / 通用攻击 / 天赋 / 大招 都继承它）。
//
// 设计原则（为了"好拆、好插"）：
//   1. 公共流程写在父类：激活 -> 挂冷却 -> 播动画(有就播) -> 延迟 -> 结算 -> 结束。
//      子类基本只改"数字"（半径、倍率、冷却、蒙太奇），不动流程。
//      想加一个新技能 = 新建一个子类 + 构造函数里填几行，不用碰已有代码。
//   2. 所有表现资产（Montage / GameplayCue）都允许为空：为空就跳过，
//      伤害照样算。所以现在还没做动作/特效/蒙太奇，也能把整条链路跑通。
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Engine/EngineTypes.h"
#include "GameplayTagContainer.h"
#include "MyGameplayAbility.generated.h"

class UAnimMontage;
class UGameplayEffect;
class UTexture2D;

/**
 * 技能栏 UI 用的一组展示信息（图标 / 名字 / 简介）。
 * 为什么做成一个结构体：UI 一次调用就能把三样都取齐，蓝图里只摆一个节点。
 */
USTRUCT(BlueprintType)
struct FMyAbilityUIInfo
{
	GENERATED_BODY()

	/** 已经加载好的贴图（不是软引用）。UI 直接接「Set Brush from Texture」即可 */
	UPROPERTY(BlueprintReadOnly, Category = "MyAbility|UI")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "MyAbility|UI")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "MyAbility|UI")
	FText Description;
};

UCLASS(Abstract)
class MY_AWAKING_GAME_API UMyGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMyGameplayAbility();

	// ===== 身份 =====
	/** 本技能占哪个输入槽。子类构造函数里填；授予时会被写进技能规格的动态标签 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Input")
	FGameplayTag InputTag;

	// ===== 表现资产（都可以留空，留空不影响伤害）=====
	/** 技能动画 —— 留空就不播 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Presentation")
	TObjectPtr<UAnimMontage> Montage;

	/** 命中 / 斩杀时触发的 GameplayCue 标签（表现层资产靠它触发）。留空则不触发 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Presentation")
	FGameplayTag HitCueTag;

	// ===== 调试 =====
	/**
	 * 命中后在场景里画一条线（自己 → 被打的人）+ 一个黄点，用来肉眼确认"这一下到底打没打到"。
	 * 只看直接伤害命中的目标，miss 不画。正式版本在技能蓝图（或 C++ 子类）里关掉即可。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Debug")
	bool bShowHitDebug = true;

	/** 调试线 / 点的显示时长（秒） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Debug", meta = (ClampMin = "0.0", EditCondition = "bShowHitDebug"))
	float HitDebugDrawTime = 0.8f;

	// ===== 技能栏 UI 用的展示信息（全都可以留空，留空不影响战斗）=====
	//
	// 为什么放在技能类上而不是单独做一张数据表：
	//   技能栏 UI 会按输入槽去查"当前装的哪个技能类"，再读它的这些字段。
	//   于是「换技能 / 觉醒抽到别的天赋」时，UI 自动跟着变，不用再维护第二份数据。
	//
	// ⚠️ 图标必须用软引用（TSoftObjectPtr）：
	//   硬引用 + UMG 的自动转换节点会导致图标加载失败显示成白方块，
	//   UI 那边要用「Set Brush from Soft Texture」来加载。
	/** 技能图标（软引用）。留空 = UI 显示默认图 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|UI")
	TSoftObjectPtr<UTexture2D> Icon;

	/** 技能名（悬停提示的标题） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|UI")
	FText DisplayName;

	/** 技能简介（悬停提示的正文，写两三句就行） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|UI")
	FText Description;

	/**
	 * 按技能类取出上面三个展示字段（蓝图节点名：Get Ability UI Info）。
	 *
	 * 为什么不用蓝图自带的「Get Class Defaults」：
	 *   那个节点读 TSoftObjectPtr 这类软引用属性时会返回空（不报错），
	 *   于是图标永远是白块、名字永远是空的 —— 这正是技能栏踩过的坑。
	 *   这里在 C++ 里直接读类的 CDO，三个值一定和类默认值里填的一致。
	 */
	UFUNCTION(BlueprintPure, Category = "MyAbility|UI", meta = (DisplayName = "Get Ability UI Info"))
	static FMyAbilityUIInfo GetAbilityUIInfo(TSubclassOf<UMyGameplayAbility> AbilityClass);

	// ===== 节奏 =====
	/** 命中结算延迟（秒）。没动画时保持 0 = 按下立刻结算；以后有动画了，调成和挥砍命中帧对齐 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Timing", meta = (ClampMin = "0.0"))
	float HitDelay = 0.f;

	/** 冷却时长（秒）。0 = 不进冷却 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Timing", meta = (ClampMin = "0.0"))
	float CooldownDuration = 0.f;

	/**
	 * 技能占用时长（秒）。结算完不会立刻结束，而是等这么久才结束 —— 期间"正在放技能"的互斥标签还在，
	 * 所以它同时充当"无冷却技能的防连点间隔"和"动作没播完不能接着放"的占位。
	 * 0 = 结算完立刻结束（老行为）。有蒙太奇时取「蒙太奇长度」和这个值的较大者。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Timing", meta = (ClampMin = "0.0"))
	float ActionHoldTime = 0.f;

	/** 冷却用的 GE，默认是 C++ 的 UGE_Cooldown（一条 GE 服务所有技能，时长靠 SetByCaller 传）*/
	UPROPERTY(EditDefaultsOnly, Category = "MyAbility|Timing")
	TSubclassOf<UGameplayEffect> CooldownEffectClass;

	/**
	 * "冷却豁免"：只要释放者身上带着这里面的任意一个标签，本次就不进冷却。
	 * 直接服务 Boss 狂暴（狂暴时技能无冷却）——把 State.Boss.Enraged 填进来即可。
	 * 玩家身上没有这些标签，所以对玩家技能毫无影响。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Timing")
	FGameplayTagContainer CooldownSkipTags;

	/**
	 * 狂暴时冷却缩短倍率（只对 Boss 技能有用）。
	 * 1.0 = 不变；0.5 = 狂暴时冷却减半。狂暴标签 = State.Boss.Enraged。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Timing", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnragedCooldownScale = 1.f;

	// ===== 消耗 =====
	/** 蓝耗。0 = 不耗蓝（普攻 / Boss 技能）。蓝不够时技能直接放不出来，也不进冷却 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Cost", meta = (ClampMin = "0.0"))
	float ManaCost = 0.f;

	// ===== 伤害 =====
	/** 伤害倍率：写进 GE_Damage 的 SetByCaller（普攻 1.0、共有技能 1.5 …） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Damage", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;

	/** 固定伤害：不乘攻击力，直接加在最终伤害上（和倍率可以同时用；都为 0 就纯靠效果） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Damage", meta = (ClampMin = "0.0"))
	float FlatDamage = 0.f;

	/**
	 * 整体伤害倍率：同时乘在「倍率伤害」和「固定伤害」上（1 = 按原值）。
	 * 现在玩家攻击力提到 100 了，所以玩家技能 / Boss 技能都用默认的 1。
	 * 留这个字段是为了以后整体调平衡时只改一处：想全技能放大就填 2，想削弱就填 0.5。
	 * 只影响直接伤害和技能挂的持续伤害，不影响治疗。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Damage", meta = (ClampMin = "0.0"))
	float DamageScale = 1.f;

	/** 本次伤害是否无视防御（金元素的无视防御是"buff 期间一直生效"，走标签，不走这个开关） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Damage")
	bool bIgnoreDefense = false;

	/** 伤害 GE，默认是 C++ 的 UGE_Damage（伤害公式写在 UExecCalc_Damage 里） */
	UPROPERTY(EditDefaultsOnly, Category = "MyAbility|Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	// ===== 目标选择 =====
	/** 命中判定半径（厘米），以自己为中心 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Targeting", meta = (ClampMin = "0.0"))
	float HitRadius = 200.f;

	/** true = 打半径内全部目标；false = 只打最近的那一个 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Targeting")
	bool bHitAllTargetsInRadius = false;

	/** 是否允许打到带 State.Team.Ally 标签的自己人（大招的"队友伤害"开关） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Targeting")
	bool bCanHitAllies = false;

	/**
	 * 只打"正前方"一定角度内的目标 —— 给远程法师那种"往前放法术波"用。
	 *   false（默认）= 近战老规矩：以自己为中心，一圈都能打到；
	 *   true         = 身后的敌人打不到，只有正前方扇形里的才算。
	 * 近战横扫（战士）也可以打开，这样"人贴在背后"就砍不到了，手感更正常。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Targeting")
	bool bUseForwardCone = false;

	/**
	 * 锥形半角（度）。只在 bUseForwardCone = true 时生效。
	 *   45 = 正前方 90° 的扇形；度数越大扇形越"宽"，越小越"直"。
	 * 判定时只用水平方向（忽略上下），免得脚边/头顶的目标被误判出去。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Targeting", meta = (ClampMin = "0.0", ClampMax = "180.0", EditCondition = "bUseForwardCone"))
	float ForwardConeHalfAngle = 45.f;

	// ===== 增益 / 减益 / 治疗（可选，全部留空 = 老行为：纯伤害）=====
	//
	// 为什么要做成"字段"而不是每个技能写一遍逻辑：
	//   新技能大部分是「打伤害 + 顺手挂点效果」，把效果做成可配置的数据，
	//   以后加技能只要填字段，不用动流程，也不用再改六个天赋子类。
	/** 给自己的增益 #1（配 GE_Buff；数值用下面三个 Scale/Flat 字段） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	TSubclassOf<UGameplayEffect> SelfBuffEffectClass;

	/** 给自己的增益 #2（比如金属性的"无视防御"标记，配 GE_BuffIgnoreDefense） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	TSubclassOf<UGameplayEffect> SelfBuffEffectClass2;

	/** 两个自身增益的持续时间（秒） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect", meta = (ClampMin = "0.0"))
	float SelfBuffDuration = 0.f;

	/** 自身增益 #1 的攻击力倍率增量：0.5 = ×1.5，2.0 = ×3 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float SelfBuffAttackScale = 0.f;

	/** 自身增益 #1 的防御力固定加成 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float SelfBuffDefenseFlat = 0.f;

	/** 自身增益 #1 的防御力倍率增量：1.0 = 防御 ×2 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float SelfBuffDefenseScale = 0.f;

	/** 自身增益 #1 的生命上限倍率增量：1.0 = ×2 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float SelfBuffMaxHealthScale = 0.f;

	/** 给"自己 + 范围内友方"的增益（配 GE_Buff） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	TSubclassOf<UGameplayEffect> AllyBuffEffectClass;

	/** 友方增益的作用半径（厘米） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect", meta = (ClampMin = "0.0"))
	float AllyBuffRadius = 600.f;

	/** 友方增益持续时间（秒） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect", meta = (ClampMin = "0.0"))
	float AllyBuffDuration = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float AllyBuffAttackScale = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float AllyBuffDefenseFlat = 0.f;

	/** 友方增益的防御力倍率增量：1.0 = 防御 ×2 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float AllyBuffDefenseScale = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float AllyBuffMaxHealthScale = 0.f;

	/** 给自己 + 范围内友方回血：按各自最大生命的百分比（0.05 = 回 5%） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AllyHealPercentMaxHealth = 0.f;

	/** 给命中目标挂的减益（GE_DebuffRoot = 定身；GE_DebuffAttackSpeed = 攻速减速） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	TSubclassOf<UGameplayEffect> TargetDebuffEffectClass;

	/** 目标减益持续时间（秒） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect", meta = (ClampMin = "0.0"))
	float TargetDebuffDuration = 0.f;

	/** 目标减益里的攻速倍率增量：-0.5 = 攻速减半（配 GE_DebuffAttackSpeed 时才用） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	float TargetDebuffAttackScale = 0.f;

	/** 给命中目标挂的持续伤害（GE_DamageOverTime）：每 1 秒扣一次固定值，持续 TargetDoTDuration 秒 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect")
	TSubclassOf<UGameplayEffect> TargetDoTEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect", meta = (ClampMin = "0.0"))
	float TargetDoTDuration = 0.f;

	/** 每跳扣多少（填正数，施加时自动转成负值扣血） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Effect", meta = (ClampMin = "0.0"))
	float TargetDoTFlatPerTick = 0.f;

	/** 给目标施加一次伤害；用本技能的 DamageEffectClass 和 DamageMultiplier */
	UFUNCTION(BlueprintCallable, Category = "MyAbility|Damage")
	bool ApplyDamageToTarget(AActor* Target) const;

	/** 蓝够不够放这个技能（0 消耗永远够） */
	UFUNCTION(BlueprintPure, Category = "MyAbility|Cost")
	bool HasEnoughMana() const;

	/** 扣蓝（走 ASC 的属性修改，蓝条 UI 会收到变化事件） */
	void PayManaCost();

	/**
	 * 覆盖引擎版：告诉引擎"本技能的冷却标签是哪些"。
	 * 引擎默认从"冷却 GE 的授予标签"里取，那样每个技能就得各配一个 GE；
	 * 这里改成取本技能自己的 MyCooldownTags，于是所有技能共用同一个 UGE_Cooldown，
	 * 冷却只挡自己、不挡别人。
	 */
	virtual const FGameplayTagContainer* GetCooldownTags() const override;

protected:
	// ===== 统一流程（子类基本不用重写）=====
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** ===== 子类唯一需要重写的地方：真正的命中结算。默认实现 = 按半径打伤害 ===== */
	UFUNCTION(BlueprintCallable, Category = "MyAbility|Damage")
	virtual void ExecuteHit();

	/** 本技能专属的冷却标签（子类构造函数里 AddTag：Cooldown.Skill.X） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MyAbility|Timing")
	FGameplayTagContainer MyCooldownTags;

	/** 找出半径内可命中的目标（必须持有 ASC；带 State.Team.Ally 的按 bIncludeAllies 过滤） */
	void GatherTargets(float Radius, bool bIncludeAllies, TArray<AActor*>& OutTargets) const;

	/** 找出半径内的自己人（一定包含自己），给"加 buff / 回血"用 */
	void GatherAllies(float Radius, TArray<AActor*>& OutAllies) const;

	/** 结算时统一施加自身增益 + 友方增益 + 友方治疗（没配就什么都不做） */
	void ApplySupportEffects();

	/** 结算时给单个命中目标挂减益 / 持续伤害（没配就什么都不做） */
	void ApplyTargetEffects(AActor* Target);

	/**
	 * 施加一个 GE_Buff 型的增益。
	 * Duration / AttackScale / DefenseFlat / DefenseScale / MaxHealthScale 都是 SetByCaller 通道，没用的传 0。
	 */
	bool ApplyBuffToTarget(AActor* Target, TSubclassOf<UGameplayEffect> BuffClass, float Duration, float AttackScale, float DefenseFlat, float DefenseScale, float MaxHealthScale);

	/** 按目标最大生命的百分比回血，返回实际回血量（目标没 ASC / 已满血返回 0） */
	float HealTargetByMaxHealthPercent(AActor* Target, float Percent) const;

	/** 找半径内最近的一个目标，没有就返回 nullptr */
	AActor* FindClosestTarget(float Radius, bool bIncludeAllies) const;

	/**
	 * 目标是不是落在"正前方锥形"里。
	 * 只在 bUseForwardCone = true 时会被 GatherTargets 调用，所以默认模板里不填也能跑。
	 */
	bool IsWithinForwardCone(const AActor* Target, const AActor* Avatar) const;

	/** 是不是"自己人"（带 State.Team.Ally 标签） */
	static bool IsAllyTarget(const AActor* Actor);

	/** 有 Cue 标签就触发一次表现层 Cue（没资源也不会报错） */
	void ExecuteHitCue();

	/** 命中调试线：从自己画一条线到目标 + 目标身上一个黄点（bShowHitDebug 关掉就什么都不做） */
	void DrawHitDebugLine(const AActor* Target) const;

	/**
	 * 释放者当前的攻击速度倍率（读 AttributeSet 的 AttackSpeed）。
	 * 取不到 / 是 0 / 是负数时一律退回 1.0，避免除零把延迟算成无穷大。
	 */
	float GetOwnerAttackSpeed() const;

	/** 有蒙太奇就播，没有就跳过（所以现在没动画也能跑） */
	void PlayMontageIfValid();

private:
	/** 延迟结算用的计时器 */
	FTimerHandle HitTimerHandle;

	/** "动作没播完"的占位计时器（ActionHoldTime / 蒙太奇长度） */
	FTimerHandle ActionEndTimerHandle;

	/** 延迟到点后：结算命中 + 结束技能 */
	void FinishHit();

	/** 真正结束技能（结算 + 占位时间到了之后调用） */
	void FinishAbility();

	/** 本次技能要占用多久：ActionHoldTime 和蒙太奇时长取大 */
	float GetActionLockTime() const;

	/** 按下瞬间就把冷却挂上（冷却从按键开始算，不等结算） */
	void ApplyCooldownEffect();
};
