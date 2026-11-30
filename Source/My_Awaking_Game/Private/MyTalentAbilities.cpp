#include "MyTalentAbilities.h"

#include "GE_Buff.h"
#include "GE_BuffIgnoreDefense.h"
#include "GE_DamageOverTime.h"
#include "GE_DebuffAttackSpeed.h"
#include "GE_DebuffRoot.h"

// 所有元素都继承 InputTag / MyCooldownTags，这里只覆盖"数字"。
//
// 注意两个数值约定（GAS 多乘算的语义）：
//   Multiplicitive 修饰符是「加百分比」：AttackScale = 0.5 -> 攻击 ×1.5；2.0 -> ×3。
//   TargetDebuffAttackScale = -0.5 -> 攻速 ×0.5（Boss 出招变慢）。
//
// 蓝耗 / 冷却写在 ManaCost / CooldownDuration 上，蓝不够技能直接放不出来。

// ===== 金：消耗 20 蓝，攻击 ×1.5 + 无视防御，持续 5 秒，CD 10 秒 =====
// 纯自我强化，不打伤害：DamageMultiplier 保持 0。
UMyTalentAbility_Metal::UMyTalentAbility_Metal()
{
	ManaCost = 20.f;
	CooldownDuration = 10.f;

	DamageMultiplier = 0.f;

	SelfBuffEffectClass = UGE_Buff::StaticClass();             // 攻击力 ×1.5
	SelfBuffAttackScale = 0.5f;
	SelfBuffEffectClass2 = UGE_BuffIgnoreDefense::StaticClass(); // 无视防御
	SelfBuffDuration = 5.f;
}

// ===== 木：消耗 25 蓝，范围内自己和友方回 5% 血 + 对敌人固定 150 伤害 + 减缓攻速，持续 5 秒，CD 20 秒 =====
UMyTalentAbility_Wood::UMyTalentAbility_Wood()
{
	ManaCost = 25.f;
	CooldownDuration = 20.f;

	// 固定 150 伤害（不乘攻击力），范围内全打
	DamageMultiplier = 0.f;
	FlatDamage = 150.f;
	HitRadius = 1000.f;          // 远程手感：够得着远处的 Boss，不用贴脸
	bHitAllTargetsInRadius = true;

	// 治疗：作用半径内所有自己人（一定包含自己）
	AllyHealPercentMaxHealth = 0.05f;
	AllyBuffRadius = 600.f;

	// 减益：攻速 ×0.5，持续 5 秒（Boss 出招频率减半）
	TargetDebuffEffectClass = UGE_DebuffAttackSpeed::StaticClass();
	TargetDebuffAttackScale = -0.5f;
	TargetDebuffDuration = 5.f;
}

// ===== 水：消耗 25 蓝，范围内群体 2 倍攻击力伤害 + 禁锢 5 秒，CD 20 秒 =====
UMyTalentAbility_Water::UMyTalentAbility_Water()
{
	ManaCost = 25.f;
	CooldownDuration = 20.f;

	DamageMultiplier = 2.0f;
	HitRadius = 1000.f;          // 和木/土保持一致：天赋都是远程
	bHitAllTargetsInRadius = true;

	TargetDebuffEffectClass = UGE_DebuffRoot::StaticClass(); // 禁锢：不能移动
	TargetDebuffDuration = 5.f;
}

// ===== 火：消耗 30 蓝，攻击 ×3，持续 10 秒，CD 20 秒 =====
UMyTalentAbility_Fire::UMyTalentAbility_Fire()
{
	ManaCost = 30.f;
	CooldownDuration = 20.f;

	DamageMultiplier = 0.f;

	SelfBuffEffectClass = UGE_Buff::StaticClass();
	SelfBuffAttackScale = 2.0f; // ×3
	SelfBuffDuration = 10.f;
}

// ===== 土：消耗 20 蓝，固定 150 伤害 + 全队防御 +50 + 敌人禁锢 10 秒 + 每秒 250 伤害，CD 25 秒 =====
UMyTalentAbility_Earth::UMyTalentAbility_Earth()
{
	ManaCost = 20.f;
	CooldownDuration = 25.f;

	// 直接伤害固定 150；剩下的伤害走下面的持续伤害
	DamageMultiplier = 0.f;
	FlatDamage = 150.f;
	HitRadius = 1000.f;          // 和木/水保持一致：天赋都是远程
	bHitAllTargetsInRadius = true;

	// 全队（含自己）防御 +50，持续 10 秒
	AllyBuffEffectClass = UGE_Buff::StaticClass();
	AllyBuffRadius = 600.f;
	AllyBuffDefenseFlat = 50.f;
	AllyBuffDuration = 10.f;

	// 减益：禁锢 10 秒
	TargetDebuffEffectClass = UGE_DebuffRoot::StaticClass();
	TargetDebuffDuration = 10.f;

	// 持续伤害：每 1 秒 250 点，持续 10 秒（施加瞬间先跳第一下）
	TargetDoTEffectClass = UGE_DamageOverTime::StaticClass();
	TargetDoTDuration = 10.f;
	TargetDoTFlatPerTick = 250.f;
}

// ===== 全属性：消耗 35 蓝，全队攻/防/生命 ×2（10 秒）+ 全图 1.5 倍攻击力伤害 + 禁锢，CD 20 秒 =====
UMyTalentAbility_Omni::UMyTalentAbility_Omni()
{
	ManaCost = 35.f;
	CooldownDuration = 20.f;

	// 全图伤害：半径给到 1500，常规地图基本等于全屏
	DamageMultiplier = 1.5f;
	HitRadius = 1500.f;
	bHitAllTargetsInRadius = true;

	// 敌人禁锢 5 秒
	TargetDebuffEffectClass = UGE_DebuffRoot::StaticClass();
	TargetDebuffDuration = 5.f;

	// 全队（含自己）攻击 / 防御 / 生命上限都 ×2，持续 10 秒
	AllyBuffEffectClass = UGE_Buff::StaticClass();
	AllyBuffRadius = 1500.f;
	AllyBuffAttackScale = 1.0f;
	AllyBuffDefenseScale = 1.0f;
	AllyBuffMaxHealthScale = 1.0f;
	AllyBuffDuration = 10.f;
}
