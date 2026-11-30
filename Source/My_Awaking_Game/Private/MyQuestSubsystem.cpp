#include "MyQuestSubsystem.h"

#include "MyInventorySubsystem.h"
#include "MyItemDefinition.h"
#include "MyProgressionSubsystem.h"
#include "MyQuestDefinition.h"

UMyInventorySubsystem* UMyQuestSubsystem::GetInventory() const
{
	UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMyInventorySubsystem>() : nullptr;
}

UMyProgressionSubsystem* UMyQuestSubsystem::GetProgression() const
{
	UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UMyProgressionSubsystem>() : nullptr;
}

const UMyQuestDefinition* UMyQuestSubsystem::GetQueryQuest() const
{
	return ActiveQuest ? ActiveQuest.Get() : LastFinishedQuest.Get();
}

bool UMyQuestSubsystem::StartQuest(UMyQuestDefinition* Quest)
{
	if (!Quest)
	{
		return false;
	}

	// 一次只能做一个任务
	if (IsQuestActive())
	{
		UE_LOG(LogTemp, Log, TEXT("[任务] 已有任务在进行中，拒绝接：%s"), *Quest->GetName());
		return false;
	}

	// 做完过就不再接（默认一次性）
	const FName QuestId = Quest->GetQuestId();
	if (!Quest->bRepeatable && FinishedQuestIds.Contains(QuestId))
	{
		UE_LOG(LogTemp, Log, TEXT("[任务] %s 已完成过，不再可接"), *QuestId.ToString());
		return false;
	}

	ActiveQuest = Quest;
	StartTime = FDateTime::UtcNow();
	CurrentState = EMyQuestState::Active;

	ObjectiveProgress.Empty();
	ObjectiveProgress.SetNumZeroed(Quest->Objectives.Num());

	// 有"按背包现有数量算"的目标，先把已有数量算进去
	SyncInventoryObjectives();

	OnQuestChanged.Broadcast();

	UE_LOG(LogTemp, Log, TEXT("[任务] 接任务：%s（目标 %d 条）"), *QuestId.ToString(), Quest->Objectives.Num());

	// 如果接的时候就全完成了（极端情况），直接结算
	if (AreAllObjectivesCompleted())
	{
		CompleteQuest(true);
	}
	return true;
}

void UMyQuestSubsystem::SyncInventoryObjectives()
{
	if (!ActiveQuest)
	{
		return;
	}

	UMyInventorySubsystem* Inventory = GetInventory();
	if (!Inventory)
	{
		return;
	}

	for (int32 Index = 0; Index < ActiveQuest->Objectives.Num(); ++Index)
	{
		const FMyQuestObjective& Objective = ActiveQuest->Objectives[Index];
		if (Objective.bCountInventoryOnStart && Objective.Type == EMyQuestType::Collect)
		{
			const int32 Have = Inventory->GetCountByItemId(Objective.TargetId);
			ObjectiveProgress[Index] = FMath::Clamp(Have, 0, Objective.RequiredCount);
		}
	}
}

bool UMyQuestSubsystem::ReportProgress(FName TargetId, int32 Delta)
{
	if (!IsQuestActive() || Delta <= 0)
	{
		return false;
	}

	bool bChanged = false;
	for (int32 Index = 0; Index < ActiveQuest->Objectives.Num(); ++Index)
	{
		const FMyQuestObjective& Objective = ActiveQuest->Objectives[Index];
		if (Objective.TargetId != TargetId)
		{
			continue;
		}

		const int32 Before = ObjectiveProgress[Index];
		ObjectiveProgress[Index] = FMath::Clamp(Before + Delta, 0, Objective.RequiredCount);
		if (ObjectiveProgress[Index] != Before)
		{
			bChanged = true;
		}
	}

	if (!bChanged)
	{
		return false;
	}

	OnQuestChanged.Broadcast();

	// 全部目标完成 = 自动成功
	if (AreAllObjectivesCompleted())
	{
		CompleteQuest(true);
	}
	return true;
}

bool UMyQuestSubsystem::AreAllObjectivesCompleted() const
{
	const UMyQuestDefinition* Quest = GetQueryQuest();
	if (!Quest || Quest->Objectives.Num() == 0)
	{
		return false;
	}

	if (ObjectiveProgress.Num() != Quest->Objectives.Num())
	{
		return false;
	}

	for (int32 Index = 0; Index < Quest->Objectives.Num(); ++Index)
	{
		if (ObjectiveProgress[Index] < Quest->Objectives[Index].RequiredCount)
		{
			return false;
		}
	}
	return true;
}

bool UMyQuestSubsystem::TurnInQuest()
{
	if (!IsQuestActive() || !ActiveQuest)
	{
		return false;
	}

	UMyQuestDefinition* Quest = ActiveQuest;
	UMyInventorySubsystem* Inventory = GetInventory();
	if (!Inventory)
	{
		return false;
	}

	// 只处理"收集任务"：没有收集目标的任务（击杀 / 到达）不在这里交付
	int32 CollectedTotal = 0;
	bool bHasCollectObjective = false;
	for (const FMyQuestObjective& Objective : Quest->Objectives)
	{
		if (Objective.Type == EMyQuestType::Collect)
		{
			bHasCollectObjective = true;
			CollectedTotal += Inventory->GetCountByItemId(Objective.TargetId);
		}
	}
	if (!bHasCollectObjective)
	{
		return false;
	}

	// 空手不交付：避免玩家碰一下就白拿保底经验
	if (CollectedTotal <= 0)
	{
		return false;
	}

	// 达标判定：收集目标看背包实际数量，其他目标看已记录进度
	bool bAllMet = true;
	for (int32 Index = 0; Index < Quest->Objectives.Num(); ++Index)
	{
		const FMyQuestObjective& Objective = Quest->Objectives[Index];
		if (Objective.Type == EMyQuestType::Collect)
		{
			if (Inventory->GetCountByItemId(Objective.TargetId) < Objective.RequiredCount)
			{
				bAllMet = false;
			}
		}
		else if (ObjectiveProgress.IsValidIndex(Index) && ObjectiveProgress[Index] < Objective.RequiredCount)
		{
			bAllMet = false;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[任务] 交付：%s（%s）"),
		*Quest->GetQuestId().ToString(),
		bAllMet ? TEXT("达标") : TEXT("不足，按失败结算"));

	return CompleteQuest(bAllMet);
}

bool UMyQuestSubsystem::CompleteQuest(bool bSuccess)
{
	if (!IsQuestActive() || !ActiveQuest)
	{
		return false;
	}

	UMyQuestDefinition* Quest = ActiveQuest;
	const FName QuestId = Quest->GetQuestId();

	// 1. 先记结果，后面的奖励就算失败也不会把状态弄乱
	CurrentState = bSuccess ? EMyQuestState::Succeeded : EMyQuestState::Failed;
	LastResult = CurrentState;

	// 2. 回收收集目标：只要配了 bConsumeItemsOnFinish，成功/失败都回收
	//    回收量 = min(背包数量, 目标需求)：不足全收，超量只收需求数量
	if (Quest->bConsumeItemsOnFinish)
	{
		if (UMyInventorySubsystem* Inventory = GetInventory())
		{
			for (const FMyQuestObjective& Objective : Quest->Objectives)
			{
				if (Objective.Type != EMyQuestType::Collect || Objective.TargetId.IsNone())
				{
					continue;
				}

				const int32 Have = Inventory->GetCountByItemId(Objective.TargetId);
				const int32 Take = FMath::Min(Have, Objective.RequiredCount);
				if (Take <= 0)
				{
					continue;
				}

				if (UMyItemDefinition* ItemDef = Inventory->FindItemById(Objective.TargetId))
				{
					Inventory->RemoveItem(ItemDef, Take);
					UE_LOG(LogTemp, Log, TEXT("[任务] 回收：%s x%d（背包原有 %d，需求 %d）"),
						*Objective.TargetId.ToString(), Take, Have, Objective.RequiredCount);
				}
			}
		}
	}

	// 3. 经验：成功 / 失败都给（成败都进学府，所以失败也有保底经验）
	if (UMyProgressionSubsystem* Progression = GetProgression())
	{
		const int32 RewardExp = bSuccess ? Quest->RewardExpOnSuccess : Quest->RewardExpOnFailure;
		if (RewardExp > 0)
		{
			Progression->AddExperience(RewardExp);
		}

		if (bSuccess && !Quest->TitleOnSuccess.IsNone())
		{
			Progression->UnlockTitle(Quest->TitleOnSuccess);
		}
	}

	// 4. 记入"已完成"，以后不再可接（可重复任务除外）
	if (!Quest->bRepeatable)
	{
		FinishedQuestIds.Add(QuestId);
	}

	// 5. 清当前任务，但把指针留在 LastFinishedQuest 给结果 UI 用
	LastFinishedQuest = Quest;
	ActiveQuest = nullptr;

	OnQuestChanged.Broadcast();
	OnQuestFinished.Broadcast(CurrentState);

	UE_LOG(LogTemp, Log, TEXT("[任务] 结束：%s（%s）"), *QuestId.ToString(), bSuccess ? TEXT("成功") : TEXT("失败"));
	return true;
}

bool UMyQuestSubsystem::CheckTimeout()
{
	if (!IsQuestActive() || ActiveQuest->TimeLimitSeconds <= 0)
	{
		return false;
	}

	if (GetElapsedSeconds() >= static_cast<float>(ActiveQuest->TimeLimitSeconds))
	{
		UE_LOG(LogTemp, Log, TEXT("[任务] 超时：%s"), *ActiveQuest->GetQuestId().ToString());
		return CompleteQuest(false);
	}
	return false;
}

bool UMyQuestSubsystem::IsQuestFinished(FName QuestId) const
{
	return FinishedQuestIds.Contains(QuestId);
}

int32 UMyQuestSubsystem::GetObjectiveCount() const
{
	const UMyQuestDefinition* Quest = GetQueryQuest();
	return Quest ? Quest->Objectives.Num() : 0;
}

int32 UMyQuestSubsystem::GetObjectiveProgress(int32 Index) const
{
	return ObjectiveProgress.IsValidIndex(Index) ? ObjectiveProgress[Index] : 0;
}

int32 UMyQuestSubsystem::GetObjectiveRequiredCount(int32 Index) const
{
	const UMyQuestDefinition* Quest = GetQueryQuest();
	if (Quest && Quest->Objectives.IsValidIndex(Index))
	{
		return Quest->Objectives[Index].RequiredCount;
	}
	return 0;
}

bool UMyQuestSubsystem::IsObjectiveCompleted(int32 Index) const
{
	const int32 Required = GetObjectiveRequiredCount(Index);
	return Required > 0 && GetObjectiveProgress(Index) >= Required;
}

float UMyQuestSubsystem::GetElapsedSeconds() const
{
	if (CurrentState == EMyQuestState::None)
	{
		return 0.f;
	}
	return static_cast<float>((FDateTime::UtcNow() - StartTime).GetTotalSeconds());
}

float UMyQuestSubsystem::GetRemainingSeconds() const
{
	if (!IsQuestActive() || !ActiveQuest || ActiveQuest->TimeLimitSeconds <= 0)
	{
		return -1.f;
	}
	return FMath::Max(0.f, static_cast<float>(ActiveQuest->TimeLimitSeconds) - GetElapsedSeconds());
}

void UMyQuestSubsystem::ResetAll()
{
	ActiveQuest = nullptr;
	LastFinishedQuest = nullptr;
	ObjectiveProgress.Reset();
	CurrentState = EMyQuestState::None;
	LastResult = EMyQuestState::None;
	FinishedQuestIds.Reset();
	StartTime = FDateTime();

	OnQuestChanged.Broadcast();
}

FMyQuestSaveState UMyQuestSubsystem::CaptureSaveState() const
{
	FMyQuestSaveState State;
	State.ActiveQuest = ActiveQuest;
	State.ObjectiveProgress = ObjectiveProgress;
	State.StartTime = StartTime;
	State.CurrentState = CurrentState;
	State.LastResult = LastResult;
	State.FinishedQuestIds = FinishedQuestIds.Array();
	return State;
}

void UMyQuestSubsystem::RestoreSaveState(const FMyQuestSaveState& InState)
{
	ActiveQuest = InState.ActiveQuest;

	// 读档后"刚结束的那个任务"没有意义：结果弹窗不该再弹一次
	LastFinishedQuest = nullptr;

	ObjectiveProgress = InState.ObjectiveProgress;
	StartTime = InState.StartTime;
	CurrentState = InState.CurrentState;
	LastResult = InState.LastResult;

	FinishedQuestIds.Reset();
	for (const FName& QuestId : InState.FinishedQuestIds)
	{
		if (!QuestId.IsNone())
		{
			FinishedQuestIds.Add(QuestId);
		}
	}

	OnQuestChanged.Broadcast();

	UE_LOG(LogTemp, Log, TEXT("[任务] 读档恢复：状态 %d，目标 %d 条"),
		static_cast<int32>(CurrentState), ObjectiveProgress.Num());
}
