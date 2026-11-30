// 6 个元素天赋技能。
// 每个类只有"填数字"这一件事，想加/删/改天赋，只需要动这个文件（和对应的 .cpp）。
// 数字都是占位数，先保证能跑通，之后按策划数值直接改。
#pragma once

#include "CoreMinimal.h"
#include "MyTalentAbility.h"
#include "MyTalentAbilities.generated.h"

/** 土：范围最大，倍率偏低，适合清一群小怪 */
UCLASS()
class MY_AWAKING_GAME_API UMyTalentAbility_Earth : public UMyTalentAbility
{
	GENERATED_BODY()

public:
	UMyTalentAbility_Earth();
};

/** 火：高倍率单点爆发 */
UCLASS()
class MY_AWAKING_GAME_API UMyTalentAbility_Fire : public UMyTalentAbility
{
	GENERATED_BODY()

public:
	UMyTalentAbility_Fire();
};

/** 金：中距离单点高伤，偏"穿刺" */
UCLASS()
class MY_AWAKING_GAME_API UMyTalentAbility_Metal : public UMyTalentAbility
{
	GENERATED_BODY()

public:
	UMyTalentAbility_Metal();
};

/** 水：中等范围，均衡型 */
UCLASS()
class MY_AWAKING_GAME_API UMyTalentAbility_Water : public UMyTalentAbility
{
	GENERATED_BODY()

public:
	UMyTalentAbility_Water();
};

/** 木：范围中等，冷却最短，可以打得频繁 */
UCLASS()
class MY_AWAKING_GAME_API UMyTalentAbility_Wood : public UMyTalentAbility
{
	GENERATED_BODY()

public:
	UMyTalentAbility_Wood();
};

/** 全能：范围大、倍率高，但冷却最长 */
UCLASS()
class MY_AWAKING_GAME_API UMyTalentAbility_Omni : public UMyTalentAbility
{
	GENERATED_BODY()

public:
	UMyTalentAbility_Omni();
};
