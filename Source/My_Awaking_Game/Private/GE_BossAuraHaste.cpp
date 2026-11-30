#include "GE_BossAuraHaste.h"

#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_BossAuraHaste::UGE_BossAuraHaste()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	// 每 5 秒一跳（气息本来是 10 秒一跳，叠上这条就是 5 秒一跳 → 加速 2 倍）
	Period = FScalableFloat(5.0f);
	// 不在施加瞬间结算：持续 10 秒正好在第 5、10 秒各跳一次
	bExecutePeriodicEffectOnApplication = false;

	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;

	// 每跳 = 目标最大生命 × (-1%)，和 GE_DeathAura 单跳幅度保持一致
	FAttributeBasedFloat AttributeBased;
	AttributeBased.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
		UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute(),
		EGameplayEffectAttributeCaptureSource::Target,
		false);
	AttributeBased.AttributeCalculationType = EAttributeBasedFloatCalculationType::AttributeMagnitude;
	AttributeBased.Coefficient = FScalableFloat(-0.01f);
	AttributeBased.PreMultiplyAdditiveValue = FScalableFloat(0.0f);
	AttributeBased.PostMultiplyAdditiveValue = FScalableFloat(0.0f);

	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(AttributeBased);
	Modifiers.Add(Modifier);
}
