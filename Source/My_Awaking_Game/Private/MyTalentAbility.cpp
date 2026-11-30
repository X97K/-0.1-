#include "MyTalentAbility.h"

#include "MyGameplayTags.h"

UMyTalentAbility::UMyTalentAbility()
{
	// 6 个天赋共用同一个输入槽 Input.Skill.Talent，
	// 所以觉醒换天赋时会先把旧的收掉（见 AMyPlayerBase::GrantTalentAbility）。
	InputTag = MyTags::Input_Skill_Talent;
	MyCooldownTags.AddTag(MyTags::Cooldown_Talent.GetTag());

	// 下面是"所有天赋的公共默认值"，具体元素在子类里覆盖
	DamageMultiplier = 1.5f;
	CooldownDuration = 6.0f;
	HitRadius = 300.f;
	bHitAllTargetsInRadius = true;
}
