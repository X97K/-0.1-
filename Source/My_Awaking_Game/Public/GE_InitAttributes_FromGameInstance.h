// 属性初始化效果（C++ 版，编辑器里不再需要同名蓝图资产）。
// 作用：把 GameInstance 里算好的最终属性，一次性灌进 AttributeSet。
// 关键点：数值不写死在这里 —— 6 条修饰符全部走 SetByCaller（Data.Health / Data.MaxHealth / …），
//         由 AMyPlayerBase::InitAttributesFromGameInstance() 在运行时把值填进去。
//         好处：以后加属性只改这一个类，不用再动任何资产。
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GE_InitAttributes_FromGameInstance.generated.h"

UCLASS()
class MY_AWAKING_GAME_API UGE_InitAttributes_FromGameInstance : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UGE_InitAttributes_FromGameInstance();
};
