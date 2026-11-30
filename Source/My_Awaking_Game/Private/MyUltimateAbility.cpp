#include "MyUltimateAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "MyGameplayTags.h"
#include "MyPlayerBase.h"
#include "PlayerAbilitySystemAttributeSet.h"

UMyUltimateAbility::UMyUltimateAbility()
{
	InputTag = MyTags::Input_Skill_Ultimate;
	MyCooldownTags.AddTag(MyTags::Cooldown_Ultimate.GetTag());

	DamageMultiplier = 2.0f;     // 斩杀线以上的目标按这个倍率吃伤害
	CooldownDuration = 30.0f;    // 大招冷却长
	HitRadius = 1500.f;          // "全场"的范围
	bHitAllTargetsInRadius = true;
	bCanHitAllies = false;       // 队友伤害开关，默认关

	// 有表现资源就自动播；没有也不会报错
	HitCueTag = MyTags::GameplayCue_Ultimate_Execute;
}

void UMyUltimateAbility::ExecuteHit()
{
	// 本次是否带队友伤害：由玩家按大招时在弹窗里选，存在玩家身上，取一次就清掉（只影响这一次）
	bool bIncludeAllies = bCanHitAllies;
	if (AMyPlayerBase* Player = Cast<AMyPlayerBase>(GetAvatarActorFromActorInfo()))
	{
		if (Player->ConsumeUltimateIncludeAllies())
		{
			bIncludeAllies = true;
		}
	}

	TArray<AActor*> Targets;
	GatherTargets(HitRadius, bIncludeAllies, Targets);

	for (AActor* Target : Targets)
	{
		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
		if (!TargetASC)
		{
			continue;
		}

		const float Health = TargetASC->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetHealthAttribute());
		const float MaxHealth = TargetASC->GetNumericAttribute(UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute());

		if (MaxHealth > 0.f && Health > 0.f && Health <= MaxHealth * ExecuteHealthThreshold)
		{
			// 斩杀：直接把当前生命清空。这是"处决"不是"伤害"，所以不吃防御。
			TargetASC->ApplyModToAttribute(UPlayerAbilitySystemAttributeSet::GetHealthAttribute(), EGameplayModOp::Override, 0.f);
			DrawHitDebugLine(Target);
		}
		else
		{
			// 血量还在斩杀线以上：走普通伤害
			ApplyDamageToTarget(Target);
			DrawHitDebugLine(Target);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[大招] 队友伤害=%s | 命中 %d 个目标"),
		bIncludeAllies ? TEXT("开") : TEXT("关"), Targets.Num());

	if (Targets.Num() > 0)
	{
		ExecuteHitCue();
	}
}
