#include "GE_BossEnrage.h"

#include "GameplayEffect.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_BossEnrage::UGE_BossEnrage()
{
	// 一直挂着，直到 Boss 死 —— 所以用 Infinite，不给时长
	DurationPolicy = EGameplayEffectDurationType::Infinite;

	// 攻击速度 ×2。
	// 注意引擎的「Multiply」不是"直接乘"，而是"在现有值上再加一个百分比"：
	//   最终值 = 基准值 × (1 + 倍率总和)
	// 所以想要 ×2，这里要填 1.0（1 + 1 = 2）。
	FGameplayModifierInfo Modifier;
	Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetAttackSpeedAttribute();
	Modifier.ModifierOp = EGameplayModOp::Multiplicitive;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(1.0f));
	Modifiers.Add(Modifier);
}
