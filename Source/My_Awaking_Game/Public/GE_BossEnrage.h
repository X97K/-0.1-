// Boss 狂暴效果（C++ 版，编辑器里不需要同名蓝图资产）。
// 作用：把 AttributeSet 里的 AttackSpeed 倍率乘到 2 倍，然后一直挂着（Infinite）。
//
// 为什么"攻速双倍"要做成一个属性而不是写死开关：
//   技能基类 UMyGameplayAbility 已经统一拿 AttackSpeed 去缩放「蒙太奇播放速度」和「命中结算延迟」，
//   所以只要这个倍率变了，Boss 所有技能（普攻 + 技能）的速度会一起跟着变，不用改任何技能代码。
//
// 挂在身上那个 State.Boss.Enraged 标签不在这里配：
//   由施加方（AMyBossCharacter::ApplyEnrage）在运行时塞进 FGameplayEffectSpec::DynamicGrantedTags，
//   和冷却标签是同一套路，省掉一个 GE 组件。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_BossEnrage.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_BossEnrage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_BossEnrage();
};
