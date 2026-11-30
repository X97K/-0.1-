#include "MyBossStrikeAbility.h"

#include "MyGameplayTags.h"

UMyBossStrikeAbility::UMyBossStrikeAbility()
{
	MyCooldownTags.AddTag(MyTags::Cooldown_Boss_Strike.GetTag());

	// 不吃攻击力倍率，直接 75 点固定伤害（再按玩家防御结算一次减伤）
	DamageMultiplier = 0.f;
	FlatDamage = 75.f;

	CooldownDuration = 20.f;

	// 远程：半径开到能覆盖大部分地图，只打最近的那一个
	HitRadius = 6000.f;
	bHitAllTargetsInRadius = false;
	bUseForwardCone = false;

	// 站定后打一下就走，不需要长时间占位
	ActionHoldTime = 0.6f;

	bCanHitAllies = true;
}
