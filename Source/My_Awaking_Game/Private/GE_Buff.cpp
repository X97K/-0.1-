#include "GE_Buff.h"

#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

UGE_Buff::UGE_Buff()
{
	// 有时长：时长由施加方通过 SetByCaller(Data.Duration) 传
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	// 攻击力：倍率增量
	{
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetAttackAttribute();
		Modifier.ModifierOp = EGameplayModOp::Multiplicitive;

		FSetByCallerFloat Scale;
		Scale.DataTag = MyTags::Data_BuffAttackScale.GetTag();
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Scale);
		Modifiers.Add(Modifier);
	}

	// 防御力：固定值（土属性 +50）
	{
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetDefenseAttribute();
		Modifier.ModifierOp = EGameplayModOp::Additive;

		FSetByCallerFloat Flat;
		Flat.DataTag = MyTags::Data_BuffDefenseFlat.GetTag();
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Flat);
		Modifiers.Add(Modifier);
	}

	// 防御力：倍率增量（全属性 ×2）
	{
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetDefenseAttribute();
		Modifier.ModifierOp = EGameplayModOp::Multiplicitive;

		FSetByCallerFloat Scale;
		Scale.DataTag = MyTags::Data_BuffDefenseScale.GetTag();
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Scale);
		Modifiers.Add(Modifier);
	}

	// 生命上限：倍率增量
	{
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute();
		Modifier.ModifierOp = EGameplayModOp::Multiplicitive;

		FSetByCallerFloat Scale;
		Scale.DataTag = MyTags::Data_BuffMaxHealthScale.GetTag();
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(Scale);
		Modifiers.Add(Modifier);
	}
}
