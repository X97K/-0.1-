#include "GE_InitAttributes_FromGameInstance.h"

#include "MyGameplayTags.h"
#include "PlayerAbilitySystemAttributeSet.h"

namespace
{
	/**
	 * 加一条「SetByCaller」修饰符：目标是某个属性，数值运行时再给（靠 Data.* 标签找到）。
	 * 用 Add（Additive）不用 Override：新角色 6 个属性的基础值都是 0，0 + 最终值 = 最终值，
	 * 最省事，而且以后重复灌也不会变成怪数。
	 */
	void AddSetByCallerModifier(UGameplayEffect& Effect, FGameplayAttribute Attribute, const FGameplayTag& DataTag)
	{
		FGameplayModifierInfo Modifier;
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::Additive;

		FSetByCallerFloat SetByCaller;
		SetByCaller.DataTag = DataTag;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCaller);

		Effect.Modifiers.Add(Modifier);
	}
}

UGE_InitAttributes_FromGameInstance::UGE_InitAttributes_FromGameInstance()
{
	// 一次性生效，不做持续时长
	DurationPolicy = EGameplayEffectDurationType::Instant;

	// 生命：**先上限、后当前值**。
	// 顺序很重要：AttributeSet 的 PreAttributeChange 会把"当前生命"夹到 [0, 生命上限]，
	// 如果先灌当前值，这时上限还是 0，当前生命会被夹成 0，属性初始化就废了。
	AddSetByCallerModifier(*this, UPlayerAbilitySystemAttributeSet::GetMaxHealthAttribute(), MyTags::Data_MaxHealth.GetTag());
	AddSetByCallerModifier(*this, UPlayerAbilitySystemAttributeSet::GetHealthAttribute(), MyTags::Data_Health.GetTag());

	// 蓝量：同样先上限、后当前值
	AddSetByCallerModifier(*this, UPlayerAbilitySystemAttributeSet::GetMaxManaAttribute(), MyTags::Data_MaxMana.GetTag());
	AddSetByCallerModifier(*this, UPlayerAbilitySystemAttributeSet::GetManaAttribute(), MyTags::Data_Mana.GetTag());

	// 攻防
	AddSetByCallerModifier(*this, UPlayerAbilitySystemAttributeSet::GetAttackAttribute(), MyTags::Data_Attack.GetTag());
	AddSetByCallerModifier(*this, UPlayerAbilitySystemAttributeSet::GetDefenseAttribute(), MyTags::Data_Defense.GetTag());
}
