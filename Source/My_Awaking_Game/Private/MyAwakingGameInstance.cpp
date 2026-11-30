#include "MyAwakingGameInstance.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// 变量默认值都写在头文件里，构造函数这里先留空。
// 以后要加「读档后初始化」之类的逻辑，加在这个构造函数或 Init() 里。
UMyAwakingGameInstance::UMyAwakingGameInstance()
{
}

void UMyAwakingGameInstance::ResetAwakenData()
{
	// 1. 最终属性回到初始值（与玩家初始状态一致：100 血，蓝 / 攻 / 防为 0）
	FinalHP = 100.f;
	FinalMP = 0.f;
	FinalAttack = 0.f;
	FinalDefense = 0.f;

	// 2. 技能类清空：玩家 BeginPlay 读到这里为空，就不授予天赋 / 职业通用攻击。
	//    GrantTalentAbility 传空会清掉天赋槽；GrantClassAbility 传空 = 保留 BP_PlayerBase 的默认通用攻击。
	SelectedTalentAbilityClass = nullptr;
	SelectedClassAbilityClass = nullptr;

	// 3. 清掉读档残留：重觉醒后不能让旧存档的位置 / 血蓝再覆盖一次
	bPendingRestore = false;
	bPendingTransform = false;
	PendingHP = 0.f;
	PendingMP = 0.f;
	PendingLocation = FVector::ZeroVector;
	PendingRotation = FRotator::ZeroRotator;

	// 4. 流程阶段回到体验。直接赋值不广播：调用方马上要 OpenLevel，播了也没人接。
	FlowStage = EMyFlowStage::Experience;

	UE_LOG(LogTemp, Log, TEXT("[觉醒] 已重置：属性 100/0/0/0，天赋/职业清空，待恢复数据清空，阶段回到体验"));
}

void UMyAwakingGameInstance::SetFlowStage(EMyFlowStage NewStage)
{
	// 阶段没变就不广播，避免 UI 重复刷新
	if (FlowStage == NewStage)
	{
		return;
	}

	const EMyFlowStage OldStage = FlowStage;
	FlowStage = NewStage;

	UE_LOG(LogTemp, Log, TEXT("[流程] FlowStage 切换：%d -> %d"), static_cast<int32>(OldStage), static_cast<int32>(NewStage));
	OnFlowStageChanged.Broadcast(OldStage, NewStage);
}

void UMyAwakingGameInstance::TravelToNextLevelAfterDelay(float DelaySeconds)
{
	// 没填图名 = 不切关卡。这样「觉醒广场」还没建好时，流程也能正常跑完不报错。
	if (NextLevelName.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("[流程] NextLevelName 没填，打完 Boss 不切关卡（在 BP_MyGameInstance 的 Class Defaults 里填图名即可）"));
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 重复调用 = 重新计时：先清掉上一次，避免两个倒计时都跑到点、连切两次图
	World->GetTimerManager().ClearTimer(TravelTimerHandle);

	const float Delay = FMath::Max(0.01f, DelaySeconds);
	UE_LOG(LogTemp, Log, TEXT("[流程] %.1f 秒后进入下一关：%s"), Delay, *NextLevelName.ToString());

	World->GetTimerManager().SetTimer(TravelTimerHandle, this, &UMyAwakingGameInstance::TravelToNextLevel, Delay, false);
}

void UMyAwakingGameInstance::TravelToNextLevel()
{
	if (NextLevelName.IsNone())
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[流程] 切关卡：%s"), *NextLevelName.ToString());
	UGameplayStatics::OpenLevel(this, NextLevelName);
}
