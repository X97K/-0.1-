#include "GE_BossAuraAccel.h"

#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_BossAuraAccel::UGE_BossAuraAccel()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	// 持续多久由技能那边通过 SetByCaller(Data.Duration) 传，改时长不用动这里
	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	// 每 1 秒一跳
	Period = FScalableFloat(1.0f);

	// 施加瞬间不结算：持续 5 秒就是第 1/2/3/4/5 秒各跳一次 = 5 跳
	bExecutePeriodicEffectOnApplication = false;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;

	// 每跳 = 目标最大生命 × (-5%)
	FAttributeBasedFloat AttributeBased;
	AttributeBased.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
		UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute(),
		EGameplayEffectAttributeCaptureSource::Target,
		false);
	AttributeBased.AttributeCalculationType = EAttributeBasedFloatCalculationType::AttributeMagnitude;
	AttributeBased.Coefficient = FScalableFloat(-0.05f);
	AttributeBased.PreMultiplyAdditiveValue = FScalableFloat(0.0f);
	AttributeBased.PostMultiplyAdditiveValue = FScalableFloat(0.0f);

	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(AttributeBased);
	Modifiers.Add(Modifier);
}
