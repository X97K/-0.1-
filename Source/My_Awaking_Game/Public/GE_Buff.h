// 通用增益（时长型）：一条 GE 服务所有"加攻 / 加防 / 加生命上限"的 buff。
//
// 为什么只做一个类：
//   技能之间的区别只是"哪个属性加多少"，用一个 GE + 三条 SetByCaller 就够了，
//   以后加新 buff 技能不用再新建 GE 资产。
//
// SetByCaller 通道（没用到的那条传 0 即可）：
//   Data.BuffAttackScale      攻击力倍率增量  0.5 = ×1.5，2.0 = ×3
//   Data.BuffDefenseFlat      防御力固定值    +50
//   Data.BuffMaxHealthScale   生命上限倍率增量 1.0 = ×2
//   Data.Duration             持续时间（秒）
//
// 注意引擎的 Multiply 是"在现有值上再加百分比"：最终值 = 基准 × (1 + 倍率总和)
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_Buff.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_Buff : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_Buff();
};
