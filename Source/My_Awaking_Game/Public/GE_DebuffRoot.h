// 定身（禁锢）：生效期间给目标挂 State.Debuff.Rooted，角色 Tick 看到这个标签就停移动。
// 时长由施加方通过 SetByCaller(Data.Duration) 传。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_DebuffRoot.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_DebuffRoot : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_DebuffRoot();
};
