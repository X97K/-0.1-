// Boss 角色的 C++ 基底（和玩家一个思路：GAS 逻辑全在这，蓝图只负责指资产）。
//
// 为什么 Boss 用「原生 UAbilitySystemComponent」而不是玩家那个子类：
//   玩家那个子类 UMyPlayerAbilitySystemComponent 提供的是「按输入标签授予 / 激活技能」——
//   那是给"按键触发技能"用的。Boss 的招式由行为树的 BTTask 直接按句柄激活，
//   没有"输入槽"这个概念，所以用引擎自带的 ASC 就够了。
//
// 分工一眼看明白：
//   C++ 里：组件、属性初始化、技能授予、狂暴、死亡气息倒计时、死亡处理
//   蓝图里：BP_Boss 只指「技能类 / 蒙太奇 / 死亡动画」这些资产
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayAbilitySpecHandle.h"
#include "MyBossCharacter.generated.h"

class UAbilitySystemComponent;
class UPlayerAbilitySystemAttributeSet;
class UMyGameplayAbility;
class UGameplayEffect;
class UBehaviorTree;
class UPawnSensingComponent;
class UAnimMontage;
struct FOnAttributeChangeData;

/**
 * Boss 招式表里的一项。
 * 加新招式 = 往 BP_Boss 的招式数组里加一项，不用改代码。
 */
USTRUCT(BlueprintType)
struct FBossAbilitySlot
{
	GENERATED_BODY()

	/** 这个招式用哪个技能类（UMyBossSkillAbility / UMyBossSwampAbility / UMyBossStrikeAbility 的子类） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Ability")
	TSubclassOf<UMyGameplayAbility> AbilityClass;

	/** 从第几阶段开始解锁：1 = 第一阶段就会用，2 = 二阶段起，3 = 三阶段起 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Ability", meta = (ClampMin = "1", ClampMax = "3"))
	int32 UnlockPhase = 1;
};

UCLASS()
class MY_AWAKING_GAME_API AMyBossCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMyBossCharacter();

	/** 实现 GAS 接口：别的地方（技能、行为树）靠它拿到 Boss 的 ASC */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	// ===== GAS 组件：C++ 构造函数里已经建好，蓝图里不要再手动加一份 =====
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	UAbilitySystemComponent* AbilitySystemComponent;

	/** 属性容器：和玩家共用同一个 C++ 类，属性口径一致，伤害公式对谁都成立 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	UPlayerAbilitySystemAttributeSet* AttributeSet;

	// ===== 三项数值：在 BP_Boss 的 Class Defaults 里改，改完不用碰代码 =====
	// 想再调平衡，只动这三个数字即可；要加新属性就去 AttributeSet 里加字段 + 这里加一项
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Attributes")
	float MaxHealthValue = 2000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Attributes")
	float AttackValue = 12.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Attributes")
	float DefenseValue = 1.f;

	// ===== 技能类：指向 C++ 技能类，一般不用改 =====
	/** 近距离普攻（可选：本版 Boss 主打远程，留着不影响，行为树不用它就不会放） */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Abilities")
	TSubclassOf<UMyGameplayAbility> MeleeAbilityClass;

	/**
	 * 招式表：按「解锁阶段从高到低」依次尝试，
	 * 第一个「已解锁 + 冷却好了 + 没在放别的」就会被放出来。
	 * 想加招式就往这个数组里加一项，不动代码。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Abilities")
	TArray<FBossAbilitySlot> PhaseAbilitySlots;

	// ===== 阶段判定（按绝对血量）=====
	/** 二阶段血线：血量 <= 这个值进入第二阶段（默认 1500） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Phase", meta = (ClampMin = "0.0"))
	float Phase2HealthThreshold = 1500.f;

	/** 三阶段血线：血量 <= 这个值进入第三阶段（默认 800） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Phase", meta = (ClampMin = "0.0"))
	float Phase3HealthThreshold = 800.f;

	// ===== 狂暴（半血触发，一直持续到死）=====
	/** 血量掉到这个比例（含）就自动狂暴。想改成"三分之一血狂暴"就填 0.33 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Enrage", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnrageHealthPercent = 0.5f;

	/** 狂暴 GE（就是把 AttackSpeed 乘 2 的那个）；默认 C++ 类，一般不用改 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Enrage")
	TSubclassOf<UGameplayEffect> EnrageEffectClass;

	/**
	 * 施加一次狂暴（攻速 ×2 + 挂 State.Boss.Enraged）。
	 * 自己会把关：血量没到阈值、已经狂暴过、已经死了，调了都不做事。
	 * 所以行为树的 Service 可以每 0.25 秒放心喊一次，不会把满血 Boss 喊成狂暴。
	 */
	UFUNCTION(BlueprintCallable, Category = "Boss|Enrage")
	void ApplyEnrage();

	UFUNCTION(BlueprintPure, Category = "Boss|Enrage")
	bool IsEnraged() const { return bEnraged; }

	/** 狂暴瞬间的表现钩子（吼叫 / 变红特效）：蓝图里实现，不实现也能跑 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss|Enrage")
	void OnBossEnraged();

	// ===== 死亡气息（挂在玩家身上那套）=====
	/** 死亡气息 GE（每 10 秒掉 1% 最大生命）；默认 C++ 类 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|DeathAura")
	TSubclassOf<UGameplayEffect> DeathAuraEffectClass;

	/** 致死 GE（到点直接把血清 0）；只在 bExecutePlayerOnAuraTimeout 打开时用 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|DeathAura")
	TSubclassOf<UGameplayEffect> InstantDeathEffectClass;

	/**
	 * 到点是否真的处决玩家。默认关：本作玩家不死，到点只弹「体验结束」提示。
	 * 想恢复"180 秒不打死 Boss 就死"的老行为，把这个勾上即可。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|DeathAura")
	bool bExecutePlayerOnAuraTimeout = false;

	/**
	 * 气息挂上之后多少秒算"体验结束"（默认关时会弹提示，不是死亡）。
	 * 为什么用 C++ 定时器而不是 GE 的"周期 = 时长"：
	 *   周期结算和"到点做一件事"是两回事，分开写更清楚，也不会被周期抑制策略之类的东西干扰。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|DeathAura", meta = (ClampMin = "1.0"))
	float DeathAuraTimeout = 180.f;

	/**
	 * 气息到点的表现钩子：弹「体验结束」提示（继续打 / 回去重新觉醒）。
	 * 蓝图里实现，不实现也能跑（只是没有提示）。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss|DeathAura")
	void OnDeathAuraExpired();

	/**
	 * 180 秒窗口还剩多少秒（气息倒计时）。
	 * 用途：判断「这次击杀 / 这次致命伤害是不是在窗口内提前发生的」。
	 *   返回 > 0 = 窗口还在；返回 0 = 已经到点（提示已弹过）或 Boss 已死（气息被撤掉）。
	 */
	UFUNCTION(BlueprintPure, Category = "Boss|DeathAura")
	float GetDeathAuraRemainingSeconds() const;

	/** 气息倒计时是否还在跑（等价于「180 秒窗口还开着」） */
	UFUNCTION(BlueprintPure, Category = "Boss|DeathAura")
	bool IsDeathAuraActive() const;

	/** 气息一共挂几份：默认只挂给 0 号玩家（单机够了）。以后要支持多人就改成"遍历所有玩家" */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|DeathAura")
	int32 TargetPlayerIndex = 0;

	// ===== 死亡处理 =====
	/** 死亡时往黑板写的"死了吗"键名；行为树 Decorator 读它来中止全树 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Death")
	FName BlackboardDeadKeyName = TEXT("bIsDead");

	/** 死亡瞬间的表现钩子（死亡动画）：蓝图里实现，不实现也能跑 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss|Death")
	void OnBossDied();

	UFUNCTION(BlueprintPure, Category = "Boss|Death")
	bool IsDead() const { return bIsDead; }

	/**
	 * 当前关卡里活着的 Boss（没 Boss 的关卡返回空）。
	 * 给血条 UMG 用：直接连这个节点就行，不用再写 Get All Actors Of Class。
	 * 为什么加这个：那个节点的 Class 引脚很容易配错，而且控件比 Boss 早创建时会搜不到；
	 * 这个函数每帧读一下就能同时解决「配错类」和「出生时机」两个坑。
	 */
	UFUNCTION(BlueprintPure, Category = "Boss|UI")
	static AMyBossCharacter* GetActiveBoss();

	// ===== AI / 行为树 =====
	/**
	 * Boss 的行为树资产（就是你搭的 BT_Boss）。在 BP_Boss 的 Class Defaults 里指过来。
	 * 留空 = 不跑行为树：属性、狂暴、死亡气息这些 C++ 逻辑照样跑，只是没人放招。
	 *
	 * 注意：这里必须用"直接引用资产"而不是 TSubclassOf —— 行为树资产本身就是一个对象，
	 * 不是蓝图类，用 TSubclassOf 存会丢掉"到底是哪张树"。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	/**
	 * 感知组件（PawnSensing）：负责"看到玩家"。
	 * 视野半径 / 周边视觉角度 / 感知间隔这些都在 BP_Boss 的细节面板里调，不用改代码。
	 * 看到玩家后会把玩家记下来（GetSensedTarget），行为树的 Service 优先追这个目标。
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Boss|AI")
	UPawnSensingComponent* PawnSensing;

	/** 感知到（进入视野）的玩家。没感知到就是空 */
	UFUNCTION(BlueprintPure, Category = "Boss|AI")
	AActor* GetSensedTarget() const;

	// ===== 给行为树 / BTTask / BTService 用的接口 =====
	/** 放一次近战普攻（行为树近距离分支调它）。技能在冷却 / 正在放别的技能时返回 false */
	UFUNCTION(BlueprintCallable, Category = "Boss|Abilities")
	bool ActivateMeleeAbility();

	/**
	 * 放一个「当前阶段可用、且冷却好了」的招式（行为树放技能分支调它）。
	 * 优先级：解锁阶段高的先试（三阶段 → 二阶段 → 一阶段），哪个先能放就放哪个。
	 * 全在冷却 / 正在放别的 / 已死 / 身体没站定 → 返回 false，行为树下一拍再试。
	 */
	UFUNCTION(BlueprintCallable, Category = "Boss|Abilities")
	bool ActivateBestAvailableSkill();

	/** 当前阶段：1（> 二阶段血线）/ 2 / 3（<= 三阶段血线） */
	UFUNCTION(BlueprintPure, Category = "Boss|Phase")
	int32 GetCurrentPhase() const;

	/** 远程攻击射程（厘米）。行为树用它判断"够不够得着"，够不着才追 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|AI", meta = (ClampMin = "0.0"))
	float AttackRange = 6000.f;

	// ===== 属性读取（行为树比较血量距离时用）=====
	UFUNCTION(BlueprintPure, Category = "Boss|Attributes")
	float GetHealth() const;

	UFUNCTION(BlueprintPure, Category = "Boss|Attributes")
	float GetMaxHealth() const;

	/** 当前血量占上限的比例（0~1）。BTTask / BTService 判断血量阶段用它 */
	UFUNCTION(BlueprintPure, Category = "Boss|Attributes")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Boss|Attributes")
	float GetAttack() const;

	UFUNCTION(BlueprintPure, Category = "Boss|Attributes")
	float GetDefense() const;

	// ===== 受击表现（纯资产驱动：代码只负责"掉血就播"，动作在 BP 里指）=====
	/**
	 * 受击蒙太奇。在 BP_Boss 的 Class Defaults 里指过来；留空 = 不做受击动作。
	 * 建议用 _IP 结尾的原地动作（如 Frank_RPG_Fighter_Hit_Knockback_IP），
	 * 带根运动的动作会把 Boss 推离原位。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "表现|受击")
	TObjectPtr<UAnimMontage> HitReactMontage;

	/** 两次受击动作的最小间隔（秒）。0 = 每下都播 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "表现|受击", meta = (ClampMin = "0.0"))
	float HitReactCooldown = 0.4f;

	/**
	 * 播一次受击动作。掉血时自动调；也可以在蓝图里手动调，方便单独测动画。
	 * 正在出招（有蒙太奇在播）时会跳过，保证招式动画不被打断。
	 */
	UFUNCTION(BlueprintCallable, Category = "表现|受击")
	void PlayHitReact();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 每帧检查禁锢状态（State.Debuff.Rooted）：有就锁移动，没了就恢复 */
	virtual void Tick(float DeltaTime) override;

private:
	/** 上一次播受击动作的时间（配合 HitReactCooldown 限频），-100 保证第一次必播 */
	float LastHitReactTime = -100.f;

	/** ASC 的属性变化回调：狂暴检测 + 死亡检测都在这里，不用每帧轮询 */
	void HandleHealthChanged(const FOnAttributeChangeData& Data);

	/** 灌初始属性（复用玩家那套 GE_InitAttributes_FromGameInstance，只是数值换成 Boss 的） */
	void InitAttributes();

	/**
	 * 让 AI 控制器把行为树跑起来。
	 * 放在 BeginPlay 最后一句调用 —— 那时技能已授予、属性已灌好，
	 * 行为树第一次 Tick 就能读到正常数值，不会把"上限还是 0"误判成残血。
	 */
	void StartBossBehaviorTree();

	/** 授予近战 / 招式表里的全部技能，并把句柄按相同下标存起来（行为树激活时要用） */
	void GrantBossAbilities();

	/** 给玩家挂死亡气息 + 起 180 秒定时器。找不到玩家就起个 0.25 秒重试的定时器 */
	void TryAttachDeathAura();

	void ApplyDeathAuraToTarget(AActor* TargetActor);

	/** 180 秒到点：对气息目标施加致死 GE */
	void OnDeathAuraTimeout();

	/** 清掉玩家身上的气息 + 停掉重试/倒计时两个定时器（Boss 死了就不该再拖着玩家一起死） */
	void ClearDeathAura();

	/** 血量归零：写黑板 + 停行为树 + 清气息 + 走死亡表现 */
	void HandleDeath();

	/**
	 * 把身体转向当前玩家（只转水平偏航，不抬头低头）。
	 * 放招前先转过去，否则招式会朝着自己原来的朝向放，看起来"背对玩家砍"。
	 *
	 * @param bVerbose true = 本次一定打日志（出招对准时用）；false = 平时每帧调用，
	 *                 角度差小于 2 度直接跳过，避免每帧微抖 + 日志刷屏。
	 */
	void FaceTarget(bool bVerbose = false);

	/**
	 * 站住的时候"盯着"玩家：玩家绕到身后，Boss 会自己转过去。
	 * 跑动中的朝向交给移动组件（朝跑的方向转），所以这里只在"站定且没在出招"时才转。
	 * 为什么要它：以前只有"出招成功"才会调 FaceTarget，于是只要技能没放出来，
	 * Boss 就永远背对着玩家、也永远不放招 —— 玩家绕到身后就等于无敌。
	 */
	void UpdateFacing();

	/** 出招期间临时关掉"朝移动方向转"，让 FaceTarget 转过去后不被移动组件冲掉 */
	void BeginAttackFacing(TSubclassOf<UMyGameplayAbility> AbilityClass);

	/** 出招结束（延迟一点）：把移动和"朝移动方向转"恢复回来，继续正常跑步 */
	void EndAttackFacing();

	/** 是不是站着不动（只有静止时才允许出手，避免"边跑边挥刀"的滑行感） */
	bool IsStationary() const;

	/**
	 * 放招失败日志限频：行为树 Task 和 BTService 都是高频调 ActivateBestAvailableSkill，
	 * 每次失败都打一行会刷屏（每秒 4 行）。这里保证"每 2 秒最多打一行"。
	 * 返回 true = 这次可以打。
	 */
	bool ShouldLogCastFailure();

	/** 上一次打"放招失败"日志的时间，配合 ShouldLogCastFailure 限频 */
	float LastCastFailLogTime = -100.f;

	/** 身上有没有禁锢标签（State.Debuff.Rooted） */
	bool IsRooted() const;

	/** 禁锢状态变了就切移动模式；攻击锁定期间不管（出招本身就要站定） */
	void UpdateRootState();

	/** 当前是不是被出招锁住移动（BeginAttackFacing ~ EndAttackFacing 之间） */
	bool bAttackLocked = false;

	/** 上一次 Tick 时的禁锢状态，用来判断"状态刚变化" */
	bool bIsRooted = false;

	/** PawnSensing 的"看到玩家"回调 */
	UFUNCTION()
	void HandleSeePawn(APawn* SeenPawn);

	/** 感知到的玩家（弱引用，玩家销毁也不会留野指针） */
	TWeakObjectPtr<AActor> SensedTarget;

	/** 出招对准的恢复定时器 */
	FTimerHandle AttackFacingTimerHandle;

	// 近战句柄 + 招式表句柄（下标和 PhaseAbilitySlots 一一对应）
	FGameplayAbilitySpecHandle MeleeAbilityHandle;
	TArray<FGameplayAbilitySpecHandle> PhaseAbilityHandles;

	bool bEnraged = false;
	bool bIsDead = false;

	/** 气息挂在谁身上（玩家）。用弱引用，玩家中途被销毁也不会留下野指针 */
	TWeakObjectPtr<AActor> DeathAuraTarget;

	/** 找玩家的重试定时器（玩家可能比 Boss 晚出生） */
	FTimerHandle PlayerSearchTimerHandle;

	/** 180 秒倒计时 */
	FTimerHandle DeathAuraTimeoutTimerHandle;
};
