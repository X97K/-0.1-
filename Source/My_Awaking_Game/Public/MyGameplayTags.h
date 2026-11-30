// 全工程 C++ 侧的「标签字典」——所有原生 GameplayTag 只在这里声明一次。
// 好处：标签名写错编译期直接报错；想知道有哪些标签，看这一个文件就够。
#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace MyTags
{
	// ===== 属性搬运：GE_InitAttributes 的 SetByCaller 用 =====
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Health);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_MaxHealth);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Mana);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_MaxMana);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Attack);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Defense);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_DamageMultiplier);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_HealAmount);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_CooldownDuration);

	// ===== 新机制用的数据通道 =====
	/** 固定伤害（不乘攻击力，直接扣血） */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_FlatDamage);
	/** 本次伤害是否无视防御：1 = 无视，0 = 正常减伤 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_IgnoreDefense);
	/** 时长型效果的持续秒数（buff / debuff / 持续伤害共用） */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Duration);
	/** 攻击力倍率增量：0.5 = 攻击 ×1.5，2.0 = 攻击 ×3 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_BuffAttackScale);
	/** 防御力固定加成：50 = 防御 +50 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_BuffDefenseFlat);
	/** 防御力倍率增量：1.0 = 防御 ×2（全属性技能用） */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_BuffDefenseScale);
	/** 生命上限倍率增量：1.0 = 生命上限 ×2 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_BuffMaxHealthScale);

	// ===== 输入槽：IA -> GA 的桥 =====
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Attack);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Skill_Shared);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Skill_Talent);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Input_Skill_Ultimate);

	// ===== 状态 =====
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Ability_Activating);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Character_Enemy);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Team_Ally);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_OutOfCombat);

	// ===== Boss 专用状态 =====
	/** Boss 狂暴（半血触发，一直持续到死）。技能看到它有它就跳过冷却 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Enraged);
	/** "死亡气息"挂在玩家身上，只当个标记用（掉血由 GE 的周期结算负责） */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Debuff_DeathAura);
	/** 定身（禁锢）：带这个标签的角色不能移动，由角色 Tick 统一处理 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Debuff_Rooted);
	/** 无视防御（金属性增益：生效期间玩家所有伤害都不吃防御减伤） */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Buff_IgnoreDefense);

	// ===== 冷却 =====
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_BasicAttack);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Shared);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Talent);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Ultimate);
	// Boss 每个技能各用一条，互不阻挡（一个技能冷却时不该把别的技能也锁住）
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Boss_Melee);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Boss_Skill);
	/** 一阶段：加速死亡气息 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Boss_Aura);
	/** 二阶段：死亡沼泽 */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Boss_Swamp);
	/** 三阶段：死亡凝视（直伤） */
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Boss_Strike);

	// ===== 技能动画事件（Montage 里的 AnimNotify 发出来，C++ 侧 WaitGameplayEvent 接）=====
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Hit);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Event_Ultimate_Slash);

	// ===== 表现层 Cue（注意必须以 GameplayCue. 开头，否则不触发且不报错）=====
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Combat_Hit);
	MY_AWAKING_GAME_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Ultimate_Execute);
}
