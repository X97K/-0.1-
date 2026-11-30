#include "MySharedAttackAbility.h"

#include "MyGameplayTags.h"

UMySharedAttackAbility::UMySharedAttackAbility()
{
	InputTag = MyTags::Input_Skill_Shared;
	MyCooldownTags.AddTag(MyTags::Cooldown_Shared.GetTag());

	ManaCost = 10.f;                // 消耗 10 点蓝
	DamageMultiplier = 1.2f;        // 攻击力的 1.2 倍
	CooldownDuration = 5.0f;        // 冷却 5 秒
	HitRadius = 450.f;              // 横扫范围（战士手感：贴身半个身位再往外一点）
	bHitAllTargetsInRadius = true;  // 一圈全打
}
