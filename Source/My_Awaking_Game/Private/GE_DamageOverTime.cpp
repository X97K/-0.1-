#include "GE_DamageOverTime.h"

#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_DamageOverTime::UGE_DamageOverTime()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	// 每 1 秒结算一次；施加瞬间先扣第一下（10 秒 = 正好 10 次）
	Period = FScalableFloat(1.0f);
	bExecutePeriodicEffectOnApplication = true;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;

	FSetByCallerFloat Flat;
	Flat.DataTag = MyTags::Data_FlatDamage.GetTag();
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Flat);
	Modifiers.Add(Modifier);
}
