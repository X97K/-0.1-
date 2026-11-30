// 普攻（基础攻击）。
// 参数全部由父类 UMyGameplayAbility 提供，这里只负责"填数字"。
// 以后想调手感，改下面构造函数里的几个值就行。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MyBasicAttackAbility.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UMyBasicAttackAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMyBasicAttackAbility();
};
