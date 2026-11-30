#include "MyBossSkillAbility.h"

#include "GE_BossAuraAccel.h"
#include "MyGameplayTags.h"

UMyBossSkillAbility::UMyBossSkillAbility()
{
	MyCooldownTags.AddTag(MyTags::Cooldown_Boss_Aura.GetTag());

	// 「加速死亡气息」：本体不直接造成伤害，而是给玩家叠一层高强度的腐蚀。
	// 加速效果由 GE_BossAuraAccel 负责（每 1 秒掉 5% 最大生命），
	// 和常驻的基础气息（每秒 0.1%）是叠加关系，时间一到自己消失。
	DamageMultiplier = 0.f;
	FlatDamage = 0.f;

	CooldownDuration = 15.f;      // 冷却 15 秒
	EnragedCooldownScale = 1.f;   // 阶段本身已经区分强弱，狂暴不再额外缩冷却

	// 远程：半径开到能覆盖大部分地图，范围内全打（单机就是玩家一个）
	HitRadius = 6000.f;
	bHitAllTargetsInRadius = true;
	bUseForwardCone = false;

	// 加速持续 5 秒：第 1~5 秒各跳一次，共 5 跳 = 25% 最大生命
	TargetDoTEffectClass = UGE_BossAuraAccel::StaticClass();
	TargetDoTDuration = 5.f;
	TargetDoTFlatPerTick = 0.f;   // 百分比效果不吃固定值，传 0

	ActionHoldTime = 0.5f;

	// 玩家带 State.Team.Ally，得开这个开关才打得到
	bCanHitAllies = true;
}
