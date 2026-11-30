#include "GE_DeathAura.h"

#include "GameplayEffect.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_DeathAura::UGE_DeathAura()
{
	// 一直挂着，不给时长
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	// 每 1 秒结算一次。
	// 注意：一旦配了 Period，GE 的修饰符就只在每个周期"执行一次"，
	// 不会像普通 buff 那样一直挂在属性聚合器上 —— 这正是我们想要的"每次扣 0.1%"。
	Period = FScalableFloat(1.0f);

	// 施加的那一刻先不掉血，等第一秒到了再掉
	bExecutePeriodicEffectOnApplication = false;

	// 每次给"当前生命"加一个负数：-0.1% 最大生命
	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetHealthAttribute();
	Modifier.ModifierOp = EGameplayModOp::Additive;

	// 数值来源 = 目标自己的 MaxHealth × (-0.001)，实时取值（不快照）
	FAttributeBasedFloat AttributeBased;
	AttributeBased.BackingAttribute = FGameplayEffectAttributeCaptureDefinition(
		UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute(),
		EGameplayEffectAttributeCaptureSource::Target,
		false);
	AttributeBased.AttributeCalculationType = EAttributeBasedFloatCalculationType::AttributeMagnitude;
	AttributeBased.Coefficient = FScalableFloat(-0.001f);
	AttributeBased.PreMultiplyAdditiveValue = FScalableFloat(0.0f);
	AttributeBased.PostMultiplyAdditiveValue = FScalableFloat(0.0f);

	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(AttributeBased);
	Modifiers.Add(Modifier);
}
