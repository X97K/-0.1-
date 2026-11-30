// 天赋技能父类。
// 6 个元素天赋（土/火/金/全能/水/木）逻辑完全一样，区别只在数字和资产，
// 所以只在这里放一套公共默认值，每个元素一个薄薄的子类（见 MyTalentAbilities.h）。
// 以后想加第 7 个天赋：在 MyTalentAbilities.h 里照抄一段 + 在 cpp 里改数字即可。
#pragma once

#include "CoreMinimal.h"
#include "MyGameplayAbility.h"
#include "MyTalentAbility.generated.h"

UCLASS(Abstract)
class MY_AWAKING_GAME_API UMyTalentAbility : public UMyGameplayAbility
{
	GENERATED_BODY()

public:
	UMyTalentAbility();
};
