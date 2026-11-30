#include "GE_DebuffAttackSpeed.h"

#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_DebuffAttackSpeed::UGE_DebuffAttackSpeed()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetAttackSpeedAttribute();
	Modifier.ModifierOp = EGameplayModOp::Multiplicitive;

	FSetByCallerFloat Scale;
	Scale.DataTag = MyTags::Data_BuffAttackScale.GetTag();
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Scale);
	Modifiers.Add(Modifier);
}
