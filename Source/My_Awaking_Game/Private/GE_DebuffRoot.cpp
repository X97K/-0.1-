#include "GE_DebuffRoot.h"

#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "MyGameplayTags.h"

UGE_DebuffRoot::UGE_DebuffRoot()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat SetByCallerDuration;
	SetByCallerDuration.DataTag = MyTags::Data_Duration.GetTag();
	DurationMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDuration);

	UTargetTagsGameplayEffectComponent* TargetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TargetTags"));
	FInheritedTagContainer TagChanges;
	TagChanges.Added.AddTag(MyTags::State_Debuff_Rooted.GetTag());
	TargetTags->SetAndApplyTargetTagChanges(TagChanges);
	GEComponents.Add(TargetTags);
}
