#include "MySaveSubsystem.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MyArenaSubsystem.h"
#include "MyAwakingGameInstance.h"
#include "MyInventorySubsystem.h"
#include "MyPlayerBase.h"
#include "MyProgressionSubsystem.h"
#include "MyQuestSubsystem.h"
#include "MySaveGame.h"

UMySaveGame* UMySaveSubsystem::BuildSaveObject()
{
	UMySaveGame* Save = NewObject<UMySaveGame>(this);

	UGameInstance* GameInstance = GetGameInstance();
	UMyAwakingGameInstance* MyGameInstance = Cast<UMyAwakingGameInstance>(GameInstance);

	// 1. 玩家名 / 流程阶段 / 觉醒结果 / 属性上限：都在 GameInstance 上
	if (MyGameInstance)
	{
		Save->PlayerName = MyGameInstance->PlayerName;
		Save->FlowStage = MyGameInstance->FlowStage;
		Save->SelectedTalentAbilityClass = MyGameInstance->SelectedTalentAbilityClass;
		Save->SelectedClassAbilityClass = MyGameInstance->SelectedClassAbilityClass;

		// 先按 GameInstance 的最终属性兜底；玩家在场时下面会用"身上真实的上限/攻防"覆盖
		Save->MaxHealth = MyGameInstance->FinalHP;
		Save->MaxMana = MyGameInstance->FinalMP;
		Save->Attack = MyGameInstance->FinalAttack;
		Save->Defense = MyGameInstance->FinalDefense;
	}

	// 2. 等级 / 背包 / 任务：各子系统自己打包
	if (GameInstance)
	{
		if (UMyProgressionSubsystem* Progression = GameInstance->GetSubsystem<UMyProgressionSubsystem>())
		{
			const FMyLevelInfo Info = Progression->GetLevelInfo();
			Save->RealmIndex = Info.RealmIndex;
			Save->StageIndex = Info.StageIndex;
			Save->CurrentExp = Info.CurrentExp;
			Save->TotalExp = Info.TotalExp;
			Save->Titles = Progression->GetTitles();
			Save->AcademyPoints = Progression->GetAcademyPoints();
		}

		if (UMyInventorySubsystem* Inventory = GameInstance->GetSubsystem<UMyInventorySubsystem>())
		{
			Save->InventorySlots = Inventory->GetSlots();
			Save->Gold = Inventory->GetGold();
			Save->LastStipendMonth = Inventory->GetLastStipendMonth();
		}

		if (UMyQuestSubsystem* Quest = GameInstance->GetSubsystem<UMyQuestSubsystem>())
		{
			Save->QuestState = Quest->CaptureSaveState();
		}

		// 考核成绩：考核子系统自己打包，这里只是把 8 个字段搬进存档
		if (UMyArenaSubsystem* Arena = GameInstance->GetSubsystem<UMyArenaSubsystem>())
		{
			const FMyArenaSaveState State = Arena->CaptureSaveState();

			Save->EntranceKills = State.EntranceKills;
			Save->EntranceSeconds = State.EntranceSeconds;
			Save->EntranceTier = State.EntranceTier;
			Save->AcademyName = State.AcademyName;

			Save->QuizKills = State.QuizKills;
			Save->QuizSeconds = State.QuizSeconds;
			Save->QuizTier = State.QuizTier;
			Save->QuizResourceText = State.QuizResourceText;
		}
	}

	// 3. 关卡名 / 玩家位置 / 当前血蓝
	UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (World)
	{
		Save->LevelName = FName(*UGameplayStatics::GetCurrentLevelName(World, true));

		if (AMyPlayerBase* Player = Cast<AMyPlayerBase>(UGameplayStatics::GetPlayerPawn(World, 0)))
		{
			// 用玩家身上"真实生效"的上限/攻防，避免 GameInstance 的 Final* 还没同步时存错
			Save->MaxHealth = Player->GetMaxHealth();
			Save->MaxMana = Player->GetMaxMana();
			Save->Attack = Player->GetAttack();
			Save->Defense = Player->GetDefense();

			Save->CurrentHealth = Player->GetHealth();
			Save->CurrentMana = Player->GetMana();

			Save->PlayerLocation = Player->GetActorLocation();
			Save->PlayerRotation = Player->GetActorRotation();
			Save->bHasPlayerTransform = true;
		}
	}

	// 4. 没有玩家（比如在标题界面存档）：当前值按满血满蓝算，避免读出来是个 0 血的人
	if (!Save->bHasPlayerTransform)
	{
		Save->CurrentHealth = Save->MaxHealth;
		Save->CurrentMana = Save->MaxMana;
	}

	return Save;
}

bool UMySaveSubsystem::SaveToSlot(const FString& SlotName)
{
	if (SlotName.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[存档] 槽名为空，拒绝存档"));
		return false;
	}

	UMySaveGame* Save = BuildSaveObject();
	if (!Save)
	{
		return false;
	}

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, SlotName, 0);

	UE_LOG(LogTemp, Log, TEXT("[存档] 写到槽 %s：%s（关卡 %s，等级 %d-%d，背包 %d 格）"),
		*SlotName,
		bSaved ? TEXT("成功") : TEXT("失败"),
		*Save->LevelName.ToString(),
		Save->RealmIndex,
		Save->StageIndex,
		Save->InventorySlots.Num());

	return bSaved;
}

bool UMySaveSubsystem::LoadFromSlot(const FString& SlotName)
{
	if (SlotName.IsEmpty())
	{
		return false;
	}

	UMySaveGame* Save = Cast<UMySaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Save)
	{
		UE_LOG(LogTemp, Warning, TEXT("[存档] 槽 %s 不存在或类型不对"), *SlotName);
		return false;
	}

	LoadedSave = Save;
	bHasLoadedTransform = Save->bHasPlayerTransform;

	UGameInstance* GameInstance = GetGameInstance();
	UMyAwakingGameInstance* MyGameInstance = Cast<UMyAwakingGameInstance>(GameInstance);

	// 1. GameInstance：流程阶段 / 觉醒结果 / 属性上限 / 待恢复的出生点
	if (MyGameInstance)
	{
		MyGameInstance->PlayerName = Save->PlayerName;
		MyGameInstance->FlowStage = Save->FlowStage;   // 直接赋值，不广播：蓝图马上要 OpenLevel，播了也没意义
		MyGameInstance->FinalHP = Save->MaxHealth;
		MyGameInstance->FinalMP = Save->MaxMana;
		MyGameInstance->FinalAttack = Save->Attack;
		MyGameInstance->FinalDefense = Save->Defense;
		MyGameInstance->SelectedTalentAbilityClass = Save->SelectedTalentAbilityClass;
		MyGameInstance->SelectedClassAbilityClass = Save->SelectedClassAbilityClass;

		// 玩家下次 BeginPlay 时（InitAttributes 之后）会把位置和当前血蓝盖回去
		MyGameInstance->bPendingRestore = true;
		MyGameInstance->bPendingTransform = Save->bHasPlayerTransform;
		MyGameInstance->PendingLocation = Save->PlayerLocation;
		MyGameInstance->PendingRotation = Save->PlayerRotation;
		MyGameInstance->PendingHP = Save->CurrentHealth;
		MyGameInstance->PendingMP = Save->CurrentMana;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[存档] GameInstance 不是 UMyAwakingGameInstance，读档数据没地方放"));
	}

	// 2. 各子系统：读档后等级条 / 背包 / 任务追踪都会收到广播并自动刷新
	if (GameInstance)
	{
		if (UMyProgressionSubsystem* Progression = GameInstance->GetSubsystem<UMyProgressionSubsystem>())
		{
			Progression->RestoreState(
				Save->RealmIndex,
				Save->StageIndex,
				Save->CurrentExp,
				Save->TotalExp,
				Save->Titles);
			Progression->RestoreAcademyPoints(Save->AcademyPoints);
		}

		if (UMyInventorySubsystem* Inventory = GameInstance->GetSubsystem<UMyInventorySubsystem>())
		{
			Inventory->RestoreSlots(Save->InventorySlots);
			Inventory->RestoreGold(Save->Gold);
			Inventory->SetLastStipendMonth(Save->LastStipendMonth);
		}

		if (UMyQuestSubsystem* Quest = GameInstance->GetSubsystem<UMyQuestSubsystem>())
		{
			Quest->RestoreSaveState(Save->QuestState);
		}

		// 考核成绩：读回来后，学府管家标题（GetAcademyName）就能直接用了
		if (UMyArenaSubsystem* Arena = GameInstance->GetSubsystem<UMyArenaSubsystem>())
		{
			FMyArenaSaveState State;
			State.EntranceKills = Save->EntranceKills;
			State.EntranceSeconds = Save->EntranceSeconds;
			State.EntranceTier = Save->EntranceTier;
			State.AcademyName = Save->AcademyName;

			State.QuizKills = Save->QuizKills;
			State.QuizSeconds = Save->QuizSeconds;
			State.QuizTier = Save->QuizTier;
			State.QuizResourceText = Save->QuizResourceText;

			Arena->RestoreSaveState(State);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[存档] 已读取槽 %s（关卡 %s，等级 %d-%d）"),
		*SlotName, *Save->LevelName.ToString(), Save->RealmIndex, Save->StageIndex);

	return true;
}

bool UMySaveSubsystem::DoesSlotExist(const FString& SlotName) const
{
	return !SlotName.IsEmpty() && UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

bool UMySaveSubsystem::DeleteSlot(const FString& SlotName)
{
	if (SlotName.IsEmpty())
	{
		return false;
	}

	const bool bDeleted = UGameplayStatics::DeleteGameInSlot(SlotName, 0);
	if (bDeleted && LoadedSave && LoadedSave->LevelName.IsNone())
	{
		// 清一下缓存；正常读档不受影响
		LoadedSave = nullptr;
		bHasLoadedTransform = false;
	}
	return bDeleted;
}

FName UMySaveSubsystem::GetLoadedLevelName() const
{
	return LoadedSave ? LoadedSave->LevelName : FName(NAME_None);
}
