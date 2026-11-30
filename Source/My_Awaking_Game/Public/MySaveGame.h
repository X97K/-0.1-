// 存档数据结构：一个 USaveGame = 一个存档槽里装的东西。
//
// 为什么把所有字段堆在一个类里：
//   存读档只有"一个文件"，字段集中在这里，加新东西只改这一处 + 各子系统的 Capture/Restore，
//   蓝图那边永远是「调一次 SaveToSlot / LoadFromSlot」，不用每加一个属性就回去补节点。
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "MyFlowTypes.h"
#include "MyInventoryTypes.h"
#include "MyQuestTypes.h"
#include "MySaveGame.generated.h"

class UMyGameplayAbility;

UCLASS(BlueprintType)
class MY_AWAKING_GAME_API UMySaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** 存档版本号：以后字段增删改时靠它判断"老档要不要兼容"（2 = 加了考核成绩 8 字段） */
	UPROPERTY(BlueprintReadWrite, Category = "存档")
	int32 SaveVersion = 2;

	// ===== 玩家 / 流程 =====
	UPROPERTY(BlueprintReadWrite, Category = "存档|玩家")
	FString PlayerName;

	UPROPERTY(BlueprintReadWrite, Category = "存档|流程")
	EMyFlowStage FlowStage = EMyFlowStage::Experience;

	// ===== 成长 =====
	UPROPERTY(BlueprintReadWrite, Category = "存档|成长")
	int32 RealmIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "存档|成长")
	int32 StageIndex = 1;

	UPROPERTY(BlueprintReadWrite, Category = "存档|成长")
	int32 CurrentExp = 0;

	UPROPERTY(BlueprintReadWrite, Category = "存档|成长")
	int32 TotalExp = 0;

	UPROPERTY(BlueprintReadWrite, Category = "存档|成长")
	TArray<FName> Titles;

	/** 学院积分（学府管家显示） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|成长")
	int32 AcademyPoints = 0;

	// ===== 觉醒：天赋 / 职业 =====
	UPROPERTY(BlueprintReadWrite, Category = "存档|觉醒")
	TSubclassOf<UMyGameplayAbility> SelectedTalentAbilityClass;

	UPROPERTY(BlueprintReadWrite, Category = "存档|觉醒")
	TSubclassOf<UMyGameplayAbility> SelectedClassAbilityClass;

	// ===== 属性：上限/攻防 + 当前血蓝 =====
	/** 生命上限（读档后写回 GameInstance 的 FinalHP，GE 再灌进 AttributeSet） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|属性")
	float MaxHealth = 100.f;

	UPROPERTY(BlueprintReadWrite, Category = "存档|属性")
	float MaxMana = 100.f;

	UPROPERTY(BlueprintReadWrite, Category = "存档|属性")
	float Attack = 100.f;

	UPROPERTY(BlueprintReadWrite, Category = "存档|属性")
	float Defense = 100.f;

	/** 当前血量（不是上限） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|属性")
	float CurrentHealth = 100.f;

	UPROPERTY(BlueprintReadWrite, Category = "存档|属性")
	float CurrentMana = 100.f;

	// ===== 位置 =====
	/** 存档时所在的关卡名（蓝图读档后拿它 OpenLevel） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|位置")
	FName LevelName;

	UPROPERTY(BlueprintReadWrite, Category = "存档|位置")
	FVector PlayerLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite, Category = "存档|位置")
	FRotator PlayerRotation = FRotator::ZeroRotator;

	/** 存档时玩家在不在场（不在场 = 不恢复位置，只恢复数据） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|位置")
	bool bHasPlayerTransform = false;

	// ===== 背包 =====
	UPROPERTY(BlueprintReadWrite, Category = "存档|背包")
	TArray<FMyItemStack> InventorySlots;

	/** 龙币 */
	UPROPERTY(BlueprintReadWrite, Category = "存档|背包")
	int32 Gold = 0;

	/** 上次领取学府月补的月份，格式 "2026-11"；空 = 从没领过 */
	UPROPERTY(BlueprintReadWrite, Category = "存档|背包")
	FString LastStipendMonth;

	// ===== 任务 =====
	UPROPERTY(BlueprintReadWrite, Category = "存档|任务")
	FMyQuestSaveState QuestState;

	// ===== 考核成绩（大考 4 个 + 学府测验 4 个）=====
	// 数据源是 UMyArenaSubsystem 的 Records：存盘时自动搬过来，蓝图不用逐个 Set。
	// 字段名和子系统里的 FMyArenaSaveState 一一对应，改名字要两边一起改。

	/** 大考击杀数 */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	int32 EntranceKills = 0;

	/** 大考用时（秒） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	float EntranceSeconds = 0.f;

	/** 大考档位 ID（ExamExcellent / ExamGood / ExamFair / ExamPass / ExamFail） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	FName EntranceTier;

	/** 录取学府名（学府管家标题显示它） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	FText AcademyName;

	/** 学府测验击杀数 */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	int32 QuizKills = 0;

	/** 学府测验用时（秒） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	float QuizSeconds = 0.f;

	/** 学府测验档位 ID（SSS / SS / S / A / B） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	FName QuizTier;

	/** 学府测验拿到的资源文字（本轮只存文字，不存实物） */
	UPROPERTY(BlueprintReadWrite, Category = "存档|考核")
	FText QuizResourceText;
};
