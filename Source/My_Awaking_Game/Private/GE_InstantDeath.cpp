#include "GE_InstantDeath.h"

#include "GameplayEffect.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_InstantDeath::UGE_InstantDeath()
{
	// 一次性结算
	DurationPolicy = EGameplayEffectDurationType::Instant;

	// 把"当前生命"直接覆盖成 0
	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Override;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(0.0f));
	Modifiers.Add(Modifier);
}
