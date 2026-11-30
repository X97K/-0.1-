#include "MyBasicAttackAbility.h"

#include "MyGameplayTags.h"

UMyBasicAttackAbility::UMyBasicAttackAbility()
{
	InputTag = MyTags::Input_Attack;
	MyCooldownTags.AddTag(MyTags::Cooldown_BasicAttack.GetTag());

	ManaCost = 0.f;              // 普攻不耗蓝
	DamageMultiplier = 0.f;      // 不乘攻击力：普攻是固定 100 点伤害
	FlatDamage = 100.f;
	CooldownDuration = 0.f;      // 无冷却
	HitRadius = 200.f;           // 近战一刀的范围
	bHitAllTargetsInRadius = false; // 普攻只打最近的那一个

	// 无冷却的"防连点"靠动作占位：一次挥砍占 0.6 秒，播完才能再按。
	// 有蒙太奇时自动改用蒙太奇长度（见技能基类 GetActionLockTime）。
	ActionHoldTime = 0.6f;
}
