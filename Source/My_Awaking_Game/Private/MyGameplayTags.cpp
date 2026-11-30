#include "MyGameplayTags.h"

// 这里只负责「把上面声明的标签真正注册进引擎」，名字和字符串必须一一对应。
namespace MyTags
{
	UE_DEFINE_GAMEPLAY_TAG(Data_Health, "Data.Health");
	UE_DEFINE_GAMEPLAY_TAG(Data_MaxHealth, "Data.MaxHealth");
	UE_DEFINE_GAMEPLAY_TAG(Data_Mana, "Data.Mana");
	UE_DEFINE_GAMEPLAY_TAG(Data_MaxMana, "Data.MaxMana");
	UE_DEFINE_GAMEPLAY_TAG(Data_Attack, "Data.Attack");
	UE_DEFINE_GAMEPLAY_TAG(Data_Defense, "Data.Defense");
	UE_DEFINE_GAMEPLAY_TAG(Data_DamageMultiplier, "Data.DamageMultiplier");
	UE_DEFINE_GAMEPLAY_TAG(Data_HealAmount, "Data.HealAmount");
	UE_DEFINE_GAMEPLAY_TAG(Data_CooldownDuration, "Data.CooldownDuration");
	UE_DEFINE_GAMEPLAY_TAG(Data_FlatDamage, "Data.FlatDamage");
	UE_DEFINE_GAMEPLAY_TAG(Data_IgnoreDefense, "Data.IgnoreDefense");
	UE_DEFINE_GAMEPLAY_TAG(Data_Duration, "Data.Duration");
	UE_DEFINE_GAMEPLAY_TAG(Data_BuffAttackScale, "Data.BuffAttackScale");
	UE_DEFINE_GAMEPLAY_TAG(Data_BuffDefenseFlat, "Data.BuffDefenseFlat");
	UE_DEFINE_GAMEPLAY_TAG(Data_BuffDefenseScale, "Data.BuffDefenseScale");
	UE_DEFINE_GAMEPLAY_TAG(Data_BuffMaxHealthScale, "Data.BuffMaxHealthScale");

	UE_DEFINE_GAMEPLAY_TAG(Input_Attack, "Input.Attack");
	UE_DEFINE_GAMEPLAY_TAG(Input_Skill_Shared, "Input.Skill.Shared");
	UE_DEFINE_GAMEPLAY_TAG(Input_Skill_Talent, "Input.Skill.Talent");
	UE_DEFINE_GAMEPLAY_TAG(Input_Skill_Ultimate, "Input.Skill.Ultimate");

	UE_DEFINE_GAMEPLAY_TAG(State_Ability_Activating, "State.Ability.Activating");
	UE_DEFINE_GAMEPLAY_TAG(State_Character_Enemy, "State.Character.Enemy");
	UE_DEFINE_GAMEPLAY_TAG(State_Team_Ally, "State.Team.Ally");
	UE_DEFINE_GAMEPLAY_TAG(State_OutOfCombat, "State.OutOfCombat");

	UE_DEFINE_GAMEPLAY_TAG(State_Boss_Enraged, "State.Boss.Enraged");
	UE_DEFINE_GAMEPLAY_TAG(State_Debuff_DeathAura, "State.Debuff.DeathAura");
	UE_DEFINE_GAMEPLAY_TAG(State_Debuff_Rooted, "State.Debuff.Rooted");
	UE_DEFINE_GAMEPLAY_TAG(State_Buff_IgnoreDefense, "State.Buff.IgnoreDefense");

	UE_DEFINE_GAMEPLAY_TAG(Cooldown_BasicAttack, "Cooldown.Skill.BasicAttack");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Shared, "Cooldown.Skill.Shared");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Talent, "Cooldown.Skill.Talent");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Ultimate, "Cooldown.Skill.Ultimate");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Boss_Melee, "Cooldown.Boss.Melee");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Boss_Skill, "Cooldown.Boss.Skill");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Boss_Aura, "Cooldown.Boss.Aura");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Boss_Swamp, "Cooldown.Boss.Swamp");
	UE_DEFINE_GAMEPLAY_TAG(Cooldown_Boss_Strike, "Cooldown.Boss.Strike");

	UE_DEFINE_GAMEPLAY_TAG(Event_Hit, "Event.Combat.Hit");
	UE_DEFINE_GAMEPLAY_TAG(Event_Ultimate_Slash, "Event.Ultimate.Slash");

	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Combat_Hit, "GameplayCue.Combat.Hit");
	UE_DEFINE_GAMEPLAY_TAG(GameplayCue_Ultimate_Execute, "GameplayCue.Ultimate.Execute");
}
