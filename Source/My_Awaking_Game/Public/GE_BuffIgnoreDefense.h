// 无视防御标记（金属性专用）：生效期间，玩家造成的所有伤害都不吃防御减伤。
// 只挂标签、不改数值，伤害计算 UExecCalc_Damage 会检查这个标签。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_BuffIgnoreDefense.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_BuffIgnoreDefense : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_BuffIgnoreDefense();
};
