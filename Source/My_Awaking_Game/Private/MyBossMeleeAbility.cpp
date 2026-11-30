#include "MyBossMeleeAbility.h"

#include "MyGameplayTags.h"

UMyBossMeleeAbility::UMyBossMeleeAbility()
{
	// 自己一条冷却标签：普攻和技能互不阻挡，Boss 两个招式可以交替用
	MyCooldownTags.AddTag(MyTags::Cooldown_Boss_Melee.GetTag());

	DamageMultiplier = 1.0f;          // 普攻就是 1 倍攻击力（Boss 攻击力 12 -> 打玩家约 12 减防御）
	CooldownDuration = 0.f;           // 无冷却：和玩家普攻一样，靠动作占位控制节奏
	ActionHoldTime = 0.8f;            // 一次挥砍占 0.8 秒（有蒙太奇时自动改用蒙太奇长度）
	HitRadius = 250.f;                // 近身一刀的范围
	bHitAllTargetsInRadius = false;   // 只打最近的那一个

	// 关键：玩家身上挂着 State.Team.Ally，而目标筛选默认"不打自己人"，
	// 所以 Boss 想打到玩家，必须把这个开关打开（单机只有一个玩家，等于"能打所有有 ASC 的东西"）。
	bCanHitAllies = true;
}
