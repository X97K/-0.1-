#include "GE_BuffIgnoreDefense.h"

#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "MyGameplayTags.h"

UGE_BuffIgnoreDefense::UGE_BuffIgnoreDefense()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	// 生效期间给目标挂 State.Buff.IgnoreDefense；时间到自动掉
	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TargetTags"));
	FInheritedTagContainer TagChanges;
	TagChanges.Added.AddTag(MyTags::State_Buff_IgnoreDefense.GetTag());
	TargetTags->SetAndApplyTargetTagChanges(TagChanges);
	GEComponents.Add(TargetTags);
}
