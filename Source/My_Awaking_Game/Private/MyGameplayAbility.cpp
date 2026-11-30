#include "MyGameplayAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "CollisionQueryParams.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GE_Cooldown.h"
#include "GE_Damage.h"
#include "GameplayEffect.h"
#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"
#include "TimerManager.h"

UMyGameplayAbility::UMyGameplayAbility()
{
	// 单机游戏：每个 Actor 一份实例，技能状态跟着角色走
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// 本地执行，不做网络预测
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;

	// 互斥：技能在跑的时候挂上 State.Ability.Activating，
	// 同时它又是"阻挡条件"，于是「正在放技能时不能再放另一个」——
	// 这一处搞定所有技能，不用每个技能单独配。
	ActivationOwnedTags.AddTag(MyTags::State_Ability_Activating.GetTag());
	ActivationBlockedTags.AddTag(MyTags::State_Ability_Activating.GetTag());

	// 默认就用 C++ 的这两个效果类；一般不用改
	DamageEffectClass = UGE_Damage::StaticClass();
	CooldownEffectClass = UGE_Cooldown::StaticClass();
}

FMyAbilityUIInfo UMyGameplayAbility::GetAbilityUIInfo(TSubclassOf<UMyGameplayAbility> AbilityClass)
{
	FMyAbilityUIInfo Out;

	// 类为空 = 这个槽还没装技能，返回空结构让 UI 显示默认白图，不报错
	if (!AbilityClass)
	{
		return Out;
	}

	// 直接读类的 CDO：值就是类默认值里填的那个，不经过蓝图节点的软引用转换
	if (const UMyGameplayAbility* CDO = Cast<UMyGameplayAbility>(AbilityClass->GetDefaultObject()))
	{
		// CDO 里存的是软引用，这里同步加载成硬引用交给 UI，
		// UI 端就能直接用「Set Brush from Texture」，不必再走软引用转换
		Out.Icon = CDO->Icon.LoadSynchronous();
		Out.DisplayName = CDO->DisplayName;
		Out.Description = CDO->Description;
	}

	return Out;
}

const FGameplayTagContainer* UMyGameplayAbility::GetCooldownTags() const
{
	// 关键点：引擎原本从"冷却 GE 的授予标签"取，这里换成"本技能自己的冷却标签"，
	// 于是所有技能可以共用同一个 UGE_Cooldown（时长靠 SetByCaller 传），
	// 而冷却只会挡住自己，不会把别的技能也一起锁住。
	return &MyCooldownTags;
}

// ============================================================================
// 统一流程
// ============================================================================

void UMyGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// 蓝不够：直接放不出来，而且不进冷却（避免"按一下没效果还进 CD"）
	if (!HasEnoughMana())
	{
		UE_LOG(LogTemp, Warning, TEXT("[技能] %s 蓝量不足（需要 %.0f），释放失败"), *GetClass()->GetName(), ManaCost);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 1.5f, FColor::Red,
				FString::Printf(TEXT("%s：蓝量不足（需要 %.0f）"), *GetClass()->GetName(), ManaCost));
		}
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	// 扣蓝放在冷却之前：冷却从"按键并成功扣蓝"开始算
	PayManaCost();

	// 本技能没有消耗，冷却也由自己管（见 ApplyCooldownEffect），所以不走 CommitAbility
	ApplyCooldownEffect();
	PlayMontageIfValid();

	// 攻速越快，命中结算越早：狂暴 Boss 攻速 2 倍 -> 延迟砍半。
	// 玩家 AttackSpeed 恒为 1.0，所以这条对玩家没影响。
	const float EffectiveHitDelay = HitDelay / GetOwnerAttackSpeed();

	if (EffectiveHitDelay <= 0.f)
	{
		// 没动画阶段：按下立刻结算
		FinishHit();
		return;
	}

	// 有动画后：等 EffectiveHitDelay 秒（对齐挥砍命中帧）再结算
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(HitTimerHandle, this, &UMyGameplayAbility::FinishHit, EffectiveHitDelay, false);
	}
	else
	{
		FinishHit();
	}
}

void UMyGameplayAbility::FinishHit()
{
	ExecuteHit();

	// 动作占位：有蒙太奇就等它播完，没蒙太奇就等 ActionHoldTime。
	// 这样"无冷却"的技能（普攻 / Boss 普攻）也不会每帧连放，而是"一个动作一次"。
	const float LockTime = GetActionLockTime();
	if (LockTime > 0.f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(ActionEndTimerHandle, this, &UMyGameplayAbility::FinishAbility, LockTime, false);
			return;
		}
	}

	FinishAbility();
}

void UMyGameplayAbility::FinishAbility()
{
	// Current* 这三个是引擎在激活时填好的，InstancedPerActor 下一直是有效的
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

float UMyGameplayAbility::GetActionLockTime() const
{
	float LockTime = ActionHoldTime;
	if (Montage)
	{
		// 蒙太奇长度 ÷ 攻速：攻速越快，动作结束得越早
		LockTime = FMath::Max(LockTime, Montage->GetPlayLength() / GetOwnerAttackSpeed());
	}
	return LockTime;
}

void UMyGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	// 技能被提前结束/取消时，把还没到点的结算计时器清掉，免得"技能结束了又打一下"
	if (HitTimerHandle.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(HitTimerHandle);
		}
		HitTimerHandle.Invalidate();
	}

	if (ActionEndTimerHandle.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ActionEndTimerHandle);
		}
		ActionEndTimerHandle.Invalidate();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

// ============================================================================
// 命中结算（子类默认不用改；大招之类的特殊逻辑才重写）
// ============================================================================

void UMyGameplayAbility::ExecuteHit()
{
	TArray<AActor*> Targets;
	if (bHitAllTargetsInRadius)
	{
		GatherTargets(HitRadius, bCanHitAllies, Targets);
	}
	else if (AActor* Closest = FindClosestTarget(HitRadius, bCanHitAllies))
	{
		Targets.Add(Closest);
	}

	// 只有配了倍率或固定伤害的技能才走"直接伤害"这一步；
	// 纯 buff / 纯 DoT 技能（金属性、Boss 技能）DamageMultiplier 和 FlatDamage 都是 0，跳过。
	const bool bHasDirectDamage = DamageMultiplier > 0.f || FlatDamage > 0.f;
	int32 DamagedCount = 0;

	for (AActor* Target : Targets)
	{
		if (bHasDirectDamage && ApplyDamageToTarget(Target))
		{
			++DamagedCount;
			DrawHitDebugLine(Target);
		}

		// 减益 / 持续伤害对每个命中目标都挂一遍
		ApplyTargetEffects(Target);
	}

	// 自身增益 + 队友增益 + 队友回血：不需要目标也能生效（金属性、火属性就是纯自身 buff）
	ApplySupportEffects();

	// 诊断日志：一次结算打了几个、打了谁，用来确认"技能到底打没打到人"
	const FString FirstTarget = Targets.Num() > 0 ? FString::Printf(TEXT("（第一个：%s）"), *Targets[0]->GetName()) : FString();
	UE_LOG(LogTemp, Log, TEXT("[技能] %s 结算：命中 %d 个目标，造成直接伤害 %d 个%s"), *GetClass()->GetName(), Targets.Num(), DamagedCount, *FirstTarget);

	// 打到人了才播命中表现
	if (DamagedCount > 0)
	{
		ExecuteHitCue();
	}
}

bool UMyGameplayAbility::HasEnoughMana() const
{
	// 0 消耗永远够：普攻 / Boss 技能不受这条影响
	if (ManaCost <= 0.f)
	{
		return true;
	}

	const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
	{
		return false;
	}

	const float Mana = ASC->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetManaAttribute());
	return Mana + KINDA_SMALL_NUMBER >= ManaCost;
}

void UMyGameplayAbility::PayManaCost()
{
	if (ManaCost <= 0.f)
	{
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
	{
		return;
	}

	// 走 ASC 的属性修改而不是直接改 AttributeSet：这样蓝条 UI 能收到变化事件
	ASC->ApplyModToAttribute(UPlayerAbilitySystemAttributeSet::GetManaAttribute(), EGameplayModOp::Additive, -ManaCost);
	UE_LOG(LogTemp, Log, TEXT("[技能] %s 消耗蓝量 %.0f"), *GetClass()->GetName(), ManaCost);
}

bool UMyGameplayAbility::ApplyDamageToTarget(AActor* Target) const
{
	if (!Target || !DamageEffectClass)
	{
		return false;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!SourceASC || !TargetASC)
	{
		return false;
	}

	FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(DamageEffectClass, GetAbilityLevel(), Context);
	if (!Spec.IsValid())
	{
		return false;
	}

	// 倍率 / 固定值 / 无视防御都走 SetByCaller：一个 GE_Damage 服务所有技能
	// DamageScale 是"整体伤害倍率"：玩家技能统一 ×5，Boss 技能保持 ×1
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_DamageMultiplier.GetTag(), DamageMultiplier * DamageScale);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_FlatDamage.GetTag(), FlatDamage * DamageScale);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_IgnoreDefense.GetTag(), bIgnoreDefense ? 1.f : 0.f);

	SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
	return true;
}

// ============================================================================
// 目标选择
// ============================================================================

void UMyGameplayAbility::GatherTargets(float Radius, bool bIncludeAllies, TArray<AActor*>& OutTargets) const
{
	OutTargets.Reset();

	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!Avatar || !World || Radius <= 0.f)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(FName(TEXT("MyAbilityTargeting")), false, Avatar);
	World->OverlapMultiByObjectType(
		Overlaps,
		Avatar->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(Radius),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Other = Overlap.GetActor();
		if (!Other || Other == Avatar)
		{
			continue; // 不打自己
		}
		if (!UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Other))
		{
			continue; // 没有 ASC 的东西掉不了血，直接跳过
		}
		if (!bIncludeAllies && IsAllyTarget(Other))
		{
			continue; // 队友伤害关闭时，跳过自己人
		}
		if (bUseForwardCone && !IsWithinForwardCone(Other, Avatar))
		{
			continue; // 开了"只打正前方"：身后的目标不算（远程法师靠这条）
		}
		OutTargets.AddUnique(Other);
	}
}

void UMyGameplayAbility::GatherAllies(float Radius, TArray<AActor*>& OutAllies) const
{
	OutAllies.Reset();

	AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!Avatar || !World)
	{
		return;
	}

	// 自己一定算：木属性的"给自己和友方回血"、土/全属性的"全队 buff"都要包含自己
	OutAllies.AddUnique(Avatar);

	if (Radius <= 0.f)
	{
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(FName(TEXT("MyAbilityAllies")), false, Avatar);
	World->OverlapMultiByObjectType(
		Overlaps,
		Avatar->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(Radius),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Other = Overlap.GetActor();
		if (!Other || Other == Avatar)
		{
			continue;
		}
		// 只认"自己人"：带 State.Team.Ally 标签的才算队友
		if (IsAllyTarget(Other))
		{
			OutAllies.AddUnique(Other);
		}
	}
}

void UMyGameplayAbility::ApplySupportEffects()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar)
	{
		return;
	}

	// 自身增益 #1（攻击 / 防御 / 生命上限）
	if (SelfBuffEffectClass && SelfBuffDuration > 0.f)
	{
		ApplyBuffToTarget(Avatar, SelfBuffEffectClass, SelfBuffDuration, SelfBuffAttackScale, SelfBuffDefenseFlat, SelfBuffDefenseScale, SelfBuffMaxHealthScale);
	}

	// 自身增益 #2（金属性的"无视防御"标记）
	if (SelfBuffEffectClass2 && SelfBuffDuration > 0.f)
	{
		ApplyBuffToTarget(Avatar, SelfBuffEffectClass2, SelfBuffDuration, 0.f, 0.f, 0.f, 0.f);
	}

	// 下面这些是"全队"效果：没有队友的时候只作用在自己身上，照样有意义
	const bool bHasAllyBuff = AllyBuffEffectClass && AllyBuffDuration > 0.f;
	const bool bHasHeal = AllyHealPercentMaxHealth > 0.f;
	if (!bHasAllyBuff && !bHasHeal)
	{
		return;
	}

	TArray<AActor*> Allies;
	GatherAllies(AllyBuffRadius, Allies);

	for (AActor* Ally : Allies)
	{
		if (bHasAllyBuff)
		{
			ApplyBuffToTarget(Ally, AllyBuffEffectClass, AllyBuffDuration, AllyBuffAttackScale, AllyBuffDefenseFlat, AllyBuffDefenseScale, AllyBuffMaxHealthScale);
		}
		if (bHasHeal)
		{
			HealTargetByMaxHealthPercent(Ally, AllyHealPercentMaxHealth);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[技能] %s 支援效果：作用 %d 个自己人（buff=%s 治疗=%s）"),
		*GetClass()->GetName(), Allies.Num(),
		bHasAllyBuff ? TEXT("是") : TEXT("否"),
		bHasHeal ? TEXT("是") : TEXT("否"));
}

void UMyGameplayAbility::ApplyTargetEffects(AActor* Target)
{
	if (!Target)
	{
		return;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!SourceASC || !TargetASC)
	{
		return;
	}

	// 减益：定身（GE_DebuffRoot）或攻速减速（GE_DebuffAttackSpeed），都由时长决定挂多久
	if (TargetDebuffEffectClass && TargetDebuffDuration > 0.f)
	{
		FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
		Context.AddSourceObject(this);

		const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(TargetDebuffEffectClass, GetAbilityLevel(), Context);
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Duration.GetTag(), TargetDebuffDuration);
			// 攻速减速同样走 Multiplicitive：-0.5 是「增量 -50%」，实际要传因子 0.5
			Spec.Data->SetSetByCallerMagnitude(MyTags::Data_BuffAttackScale.GetTag(), 1.f + TargetDebuffAttackScale);
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);

			UE_LOG(LogTemp, Log, TEXT("[技能] %s 给 %s 挂减益 %.1f 秒"), *GetClass()->GetName(), *Target->GetName(), TargetDebuffDuration);
		}
	}

	// 持续伤害：固定值每跳（土属性 50/秒）；Boss 的百分比 DoT 走同一个类，但 FlatPerTick 填 0
	if (TargetDoTEffectClass && TargetDoTDuration > 0.f)
	{
		FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
		Context.AddSourceObject(this);

		const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(TargetDoTEffectClass, GetAbilityLevel(), Context);
		if (Spec.IsValid())
		{
			Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Duration.GetTag(), TargetDoTDuration);
			// 玩家技能挂的持续伤害也跟着整体伤害倍率放大（Boss 的百分比 DoT 不走这个字段）
			Spec.Data->SetSetByCallerMagnitude(MyTags::Data_FlatDamage.GetTag(), -FMath::Abs(TargetDoTFlatPerTick * DamageScale));
			SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);

			UE_LOG(LogTemp, Log, TEXT("[技能] %s 给 %s 挂持续伤害：每跳 %.1f，持续 %.1f 秒"),
				*GetClass()->GetName(), *Target->GetName(), TargetDoTFlatPerTick * DamageScale, TargetDoTDuration);
		}
	}
}

bool UMyGameplayAbility::ApplyBuffToTarget(AActor* Target, TSubclassOf<UGameplayEffect> BuffClass, float Duration, float AttackScale, float DefenseFlat, float DefenseScale, float MaxHealthScale)
{
	if (!Target || !BuffClass)
	{
		return false;
	}

	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!SourceASC || !TargetASC)
	{
		return false;
	}

	FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(BuffClass, GetAbilityLevel(), Context);
	if (!Spec.IsValid())
	{
		return false;
	}

	// 各条修饰符都写一遍：用不到的那条传「因子 1」= 不变。
	//
	// 关键坑（UE5.3 GameplayEffectAggregator.cpp）：
	//   Multiplicitive 修饰符是「乘数因子」，不是「增量」——
	//   因子 0 会把属性直接乘成 0（生命上限变 0 → 血条瞬间空、治疗判定 MaxHealth<=0 被跳过）。
	//
	// 对外仍然保留「增量」约定（0 = 不变、1 = ×2、0.5 = ×1.5），
	// 所以这里统一 +1 换算成因子再交给 GE_Buff。
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_Duration.GetTag(), Duration);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_BuffAttackScale.GetTag(), 1.f + AttackScale);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_BuffDefenseFlat.GetTag(), DefenseFlat);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_BuffDefenseScale.GetTag(), 1.f + DefenseScale);
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_BuffMaxHealthScale.GetTag(), 1.f + MaxHealthScale);

	SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
	return true;
}

float UMyGameplayAbility::HealTargetByMaxHealthPercent(AActor* Target, float Percent) const
{
	if (!Target || Percent <= 0.f)
	{
		return 0.f;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
	if (!TargetASC)
	{
		return 0.f;
	}

	const float MaxHealth = TargetASC->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute());
	const float CurrentHealth = TargetASC->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetHealthAttribute());
	if (MaxHealth <= 0.f || CurrentHealth <= 0.f || CurrentHealth >= MaxHealth)
	{
		return 0.f;
	}

	// 只回"缺的那部分"，不要溢出血条
	const float HealAmount = FMath::Min(MaxHealth * Percent, MaxHealth - CurrentHealth);
	TargetASC->ApplyModToAttribute(UPlayerAbilitySystemAttributeSet::GetHealthAttribute(), EGameplayModOp::Additive, HealAmount);

	UE_LOG(LogTemp, Log, TEXT("[技能] %s 治疗 %s：+%.1f（%.0f%% 最大生命）"),
		*GetClass()->GetName(), *Target->GetName(), HealAmount, Percent * 100.f);
	return HealAmount;
}

bool UMyGameplayAbility::IsWithinForwardCone(const AActor* Target, const AActor* Avatar) const
{
	if (!Target || !Avatar)
	{
		return false;
	}

	// 关键：只比"水平方向"上的夹角。角色可能有俯仰（被击退、站斜坡），
	// 拿三维方向去比会把脚边 / 头顶的目标算出很大夹角，误判成"不在前面"。
	const FVector ToTarget = (Target->GetActorLocation() - Avatar->GetActorLocation()).GetSafeNormal2D();
	const FVector Forward = Avatar->GetActorForwardVector().GetSafeNormal2D();

	// 目标跟自己几乎重叠（踩在脚下）时方向算不出，直接当"在正前方"处理
	if (ToTarget.IsNearlyZero() || Forward.IsNearlyZero())
	{
		return true;
	}

	// 点乘就是两者夹角的余弦：余弦越大，夹角越小。
	// 夹角 <= 半角  等价于  余弦 >= cos(半角)
	const float CosAngle = FVector::DotProduct(Forward, ToTarget);
	const float CosLimit = FMath::Cos(FMath::DegreesToRadians(ForwardConeHalfAngle));
	return CosAngle >= CosLimit;
}

AActor* UMyGameplayAbility::FindClosestTarget(float Radius, bool bIncludeAllies) const
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar)
	{
		return nullptr;
	}

	TArray<AActor*> Candidates;
	GatherTargets(Radius, bIncludeAllies, Candidates);

	const FVector AvatarLocation = Avatar->GetActorLocation();
	AActor* Closest = nullptr;
	float ClosestDistSq = TNumericLimits<float>::Max();
	for (AActor* Candidate : Candidates)
	{
		const float DistSq = FVector::DistSquared(AvatarLocation, Candidate->GetActorLocation());
		if (DistSq < ClosestDistSq)
		{
			ClosestDistSq = DistSq;
			Closest = Candidate;
		}
	}
	return Closest;
}

bool UMyGameplayAbility::IsAllyTarget(const AActor* Actor)
{
	if (!Actor)
	{
		return false;
	}

	// 约定：带 State.Team.Ally 标签的算自己人；没带这个标签又持有 ASC 的，一律当敌人
	UAbilitySystemComponent* ASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(Actor));
	return ASC && ASC->HasMatchingGameplayTag(MyTags::State_Team_Ally.GetTag());
}

// ============================================================================
// 表现层（全是"有就上、没有就跳过"）
// ============================================================================

void UMyGameplayAbility::ExecuteHitCue()
{
	if (!HitCueTag.IsValid())
	{
		return;
	}

	FGameplayEffectContextHandle Context = MakeEffectContext(CurrentSpecHandle, CurrentActorInfo);
	Context.AddSourceObject(this);
	K2_ExecuteGameplayCue(HitCueTag, Context);
}

void UMyGameplayAbility::DrawHitDebugLine(const AActor* Target) const
{
	if (!bShowHitDebug || !Target)
	{
		return;
	}

	const AActor* Avatar = GetAvatarActorFromActorInfo();
	UWorld* World = GetWorld();
	if (!Avatar || !World)
	{
		return;
	}

	// 线画到目标"胸口高度"，看着比画到脚底直观
	const FVector From = Avatar->GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FVector To = Target->GetActorLocation() + FVector(0.f, 0.f, 50.f);

	DrawDebugLine(World, From, To, FColor::Red, false, HitDebugDrawTime, 0, 2.5f);
	DrawDebugPoint(World, To, 14.f, FColor::Yellow, false, HitDebugDrawTime);
}

void UMyGameplayAbility::PlayMontageIfValid()
{
	if (!Montage)
	{
		// 这里打日志是为了区分"技能放出来了但没动作"的两种原因：
		//   有这行 = 技能类没配蒙太奇；没有这行但还是不动 = 蒙太奇播了但 AnimBP 的 Slot 名不对。
		UE_LOG(LogTemp, Warning, TEXT("[技能] %s 没有配蒙太奇（Montage 为空），所以没有动作"), *GetClass()->GetName());
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
	{
		UE_LOG(LogTemp, Warning, TEXT("[技能] %s 播蒙太奇失败：拿不到 ASC"), *GetClass()->GetName());
		return;
	}

	// 播放速率 = 攻击速度：攻速 2 倍，动画就播 2 倍快
	const float Length = ASC->PlayMontage(this, CurrentActivationInfo, Montage, GetOwnerAttackSpeed());
	UE_LOG(LogTemp, Log, TEXT("[技能] %s 播蒙太奇 %s（长度 %.2f，实际播放 %.2f）%s"),
		*GetClass()->GetName(), *Montage->GetName(), Montage->GetPlayLength(), Length,
		Length > 0.f ? TEXT("") : TEXT(" —— 返回 0 = 没播起来，检查骨架是否一致 / AnimBP 里有没有 DefaultSlot"));
}

float UMyGameplayAbility::GetOwnerAttackSpeed() const
{
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
	{
		return 1.0f;
	}

	const float Speed = ASC->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetAttackSpeedAttribute());

	// 只在"明显不正常"时才兜底成 1.0（属性没初始化、或被乘成 0/负数）
	return Speed > KINDA_SMALL_NUMBER ? Speed : 1.0f;
}

// ============================================================================
// 冷却
// ============================================================================

void UMyGameplayAbility::ApplyCooldownEffect()
{
	if (CooldownDuration <= 0.f || !CooldownEffectClass)
	{
		return;
	}

	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC)
	{
		return;
	}

	// 冷却豁免：释放者身上带着豁免标签（Boss 狂暴 State.Boss.Enraged）就直接不进冷却。
	// 狂暴是"一直持续到死"的，所以只要它还在，后面的每次技能都不进冷却。
	if (!CooldownSkipTags.IsEmpty() && ASC->HasAnyMatchingGameplayTags(CooldownSkipTags))
	{
		return;
	}

	// 狂暴缩放：Boss 狂暴时中距离技能冷却缩短（0.5 = 减半）。
	// 玩家的 EnragedCooldownScale 恒为 1，也没有狂暴标签，所以对玩家没影响。
	float FinalCooldown = CooldownDuration;
	if (EnragedCooldownScale < 1.f && ASC->HasMatchingGameplayTag(MyTags::State_Boss_Enraged.GetTag()))
	{
		FinalCooldown *= EnragedCooldownScale;
	}
	if (FinalCooldown <= 0.f)
	{
		return;
	}

	FGameplayEffectContextHandle Context = MakeEffectContext(CurrentSpecHandle, CurrentActorInfo);
	Context.AddSourceObject(this);

	const FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(CooldownEffectClass, GetAbilityLevel(), Context);
	if (!Spec.IsValid())
	{
		return;
	}

	// 时长在这里填：UGE_Cooldown 里配的是"SetByCaller 时长"，所以一条 GE 服务所有技能
	Spec.Data->SetSetByCallerMagnitude(MyTags::Data_CooldownDuration.GetTag(), FinalCooldown);

	// 再把"本技能的冷却标签"随这一次挂到身上。
	// 这一步必须做，否则只有一个共享 GE、没有标签，冷却就挡不住任何技能。
	Spec.Data->DynamicGrantedTags.AppendTags(MyCooldownTags);

	ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
}
