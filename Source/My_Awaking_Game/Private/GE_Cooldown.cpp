#include "GE_Cooldown.h"

#include "MyGameplayTags.h"

UGE_Cooldown::UGE_Cooldown()
{
	// 必须有持续时间：冷却就是"标签挂一段时间然后自己掉"
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	// 时长不写死，运行时由施加方通过 SetByCaller 填
	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_CooldownDuration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);
}
