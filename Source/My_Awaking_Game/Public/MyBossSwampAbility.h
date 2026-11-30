// 二阶段技能「死亡沼泽」：在玩家身边随机位置放一块区域，预警 1 秒后炸一次。
//
// 为什么伤害交给 ABossGroundZone 而不是这里直接算：
//   技能只回答"放哪儿、多大、多少伤害"，"什么时候炸、炸到谁"归地面区域。
//   这样以后想改成"连续冒泡"或"叠两层"只改区域，不用碰技能。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MyBossSwampAbility.generated.h"

class ABossGroundZone;

UCLASS()
class MY_AWAKING_GAME_API UMyBossSwampAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMyBossSwampAbility();

	/** 沼泽的爆炸半径（厘米） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Swamp", meta = (ClampMin = "0.0"))
	float SwampRadius = 350.f;

	/** 预警时间（秒）：这段时间里只显示不伤害，玩家还来得及走开 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Swamp", meta = (ClampMin = "0.0"))
	float WarningTime = 1.f;

	/** 爆炸伤害（固定值，不吃攻击力倍率） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Swamp", meta = (ClampMin = "0.0"))
	float SwampDamage = 50.f;

	/** 在目标脚下多大范围内随机落点（0 = 正踩脚下） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Swamp", meta = (ClampMin = "0.0"))
	float RandomOffsetRadius = 300.f;

	/** 找目标的搜索半径：要开到能覆盖大部分地图，Boss 才不用贴着人走 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Swamp", meta = (ClampMin = "0.0"))
	float TargetSearchRadius = 6000.f;

	/** 区域 Actor 的类；想换外观就建一个 ABossGroundZone 的蓝图子类指过来 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Boss|Swamp")
	TSubclassOf<ABossGroundZone> ZoneClass;

protected:
	/** 覆盖基类的"按半径打人"：这里改成生成一块地面区域 */
	virtual void ExecuteHit() override;
};
