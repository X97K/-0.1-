#include "GE_BossDoTPercent.h"

#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_BossDoTPercent::UGE_BossDoTPercent()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	// 每 1 秒一次；施加瞬间先扣第一下（5 秒 = 5 次 × 3% = 15%）
	Period = FScalableFloat(1.0f);
	bExecutePeriodicEffectOnApplication = true;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;

	// 数值 = 目标自己的 MaxHealth × (-0.03)，实时取值
	FAttributeBasedFloat AttributeBased;
	AttributeBased.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
		UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute(),
		EGameplayEffectAttributeCaptureSource::Target,
		false);
	AttributeBased.AttributeCalculationType = EAttributeBasedFloatCalculationType::AttributeMagnitude;
	AttributeBased.Coefficient = FScalableFloat(-0.03f);
	AttributeBased.PreMultiplyAdditiveValue = FScalableFloat(0.0f);
	AttributeBased.PostMultiplyAdditiveValue = FScalableFloat(0.0f);

	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(AttributeBased);
	Modifiers.Add(Modifier);
}
