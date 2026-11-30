#include "MyPlayerAbilitySystemComponent.h"

#include "Abilities/GameplayAbility.h"
#include "GameplayAbilitySpec.h"
#include "GameplayEffect.h"
#include "MyGameplayAbility.h"

namespace
{
	/**
	 * 按输入标签找技能规格（"这个输入槽上现在装的是哪条技能"）。
	 * 三个 UI 查询函数共用这一个内部小工具。
	 */
	const FGameplayAbilitySpec* FindSpecByInputTag(const UAbilitySystemComponent& ASC, FGameplayTag InputTag)
	{
		if (!InputTag.IsValid())
		{
			return nullptr;
		}

		for (const FGameplayAbilitySpec& Spec : ASC.GetActivatableAbilities())
		{
			if (Spec.DynamicAbilityTags.HasTagExact(InputTag))
			{
				return &Spec;
			}
		}
		return nullptr;
	}

	/**
	 * 查某个技能当前的冷却：还剩多久（OutRemaining）/ 总共多长（OutDuration）。
	 *
	 * 这里刻意用和引擎「冷却拦截技能激活」完全一样的查询方式，
	 * 保证「UI 上看到的」和「真正卡住按键的」是同一件事 —— 不然会出现
	 * "UI 显示冷却好了但按了没反应"这种查不出来的鬼问题。
	 */
	void QueryCooldown(const UAbilitySystemComponent& ASC, const UGameplayAbility& Ability, float& OutRemaining, float& OutDuration)
	{
		OutRemaining = 0.f;
		OutDuration = 0.f;

		// 技能自己声明"我用哪条冷却标签"（本工程所有技能共用一条 UGE_Cooldown，
		// 靠标签区分是哪个技能的冷却，见 UMyGameplayAbility::GetCooldownTags）
		const FGameplayTagContainer* CooldownTags = Ability.GetCooldownTags();
		if (!CooldownTags || CooldownTags->IsEmpty())
		{
			return;
		}

		const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(*CooldownTags);
		const TArray<TPair<float, float>> RemainingAndDuration = ASC.GetActiveEffectsTimeRemainingAndDuration(Query);

		// 同一时刻可能挂着多条（例如改过冷却时长后的残留），取"剩余最长"的那条，
		// 和引擎内部取法保持一致
		for (const TPair<float, float>& Pair : RemainingAndDuration)
		{
			if (Pair.Key > OutRemaining)
			{
				OutRemaining = Pair.Key;
				OutDuration = Pair.Value;
			}
		}
	}
}

FGameplayAbilitySpecHandle UMyPlayerAbilitySystemComponent::GiveAbilityWithInputTag(TSubclassOf<UGameplayAbility> AbilityClass, FGameplayTag InputTag, int32 Level)
{
	if (!AbilityClass)
	{
		return FGameplayAbilitySpecHandle();
	}

	FGameplayAbilitySpec Spec(AbilityClass, FMath::Max(1, Level));

	// 这一句就是「蓝图做不到、只能 C++」的地方
	if (InputTag.IsValid())
	{
		Spec.DynamicAbilityTags.AddTag(InputTag);
	}

	return GiveAbility(Spec);
}

bool UMyPlayerAbilitySystemComponent::TryActivateAbilityByInputTag(FGameplayTag InputTag)
{
	if (!InputTag.IsValid())
	{
		return false;
	}

	bool bActivated = false;
	for (FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		if (Spec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			bActivated |= TryActivateAbility(Spec.Handle);
		}
	}
	return bActivated;
}

void UMyPlayerAbilitySystemComponent::ClearAbilitiesByInputTag(FGameplayTag InputTag)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	// 先收集再删除：不能边遍历 GetActivatableAbilities() 边 ClearAbility
	TArray<FGameplayAbilitySpecHandle> HandlesToRemove;
	for (const FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		if (Spec.DynamicAbilityTags.HasTagExact(InputTag))
		{
			HandlesToRemove.Add(Spec.Handle);
		}
	}

	for (const FGameplayAbilitySpecHandle& Handle : HandlesToRemove)
	{
		ClearAbility(Handle);
	}
}

// ===== 技能栏 UI 用的查询 =====

TSubclassOf<UMyGameplayAbility> UMyPlayerAbilitySystemComponent::GetAbilityClassForInputTag(FGameplayTag InputTag) const
{
	const FGameplayAbilitySpec* Spec = FindSpecByInputTag(*this, InputTag);
	if (!Spec || !Spec->Ability)
	{
		return nullptr;
	}

	// 返回"类"而不是实例：UI 需要的是图标 / 名字 / 简介这些配置数据，
	// 它们在类默认值（CDO）上，不在某次施法的实例上
	return Spec->Ability->GetClass();
}

float UMyPlayerAbilitySystemComponent::GetCooldownRemainingForInputTag(FGameplayTag InputTag) const
{
	const FGameplayAbilitySpec* Spec = FindSpecByInputTag(*this, InputTag);
	if (!Spec || !Spec->Ability)
	{
		return 0.f;
	}

	float Remaining = 0.f;
	float Duration = 0.f;
	QueryCooldown(*this, *Spec->Ability, Remaining, Duration);
	return Remaining;
}

float UMyPlayerAbilitySystemComponent::GetCooldownPercentForInputTag(FGameplayTag InputTag) const
{
	const FGameplayAbilitySpec* Spec = FindSpecByInputTag(*this, InputTag);
	if (!Spec || !Spec->Ability)
	{
		return 0.f;
	}

	float Remaining = 0.f;
	float Duration = 0.f;
	QueryCooldown(*this, *Spec->Ability, Remaining, Duration);

	// 除零保护：没在冷却（总时长为 0）时返回 0，交给 UI 显示成"已就绪"
	return Duration > 0.f ? FMath::Clamp(Remaining / Duration, 0.f, 1.f) : 0.f;
}
