// 任务系统用的纯数据类型。
//
// 任务目标做成"数组 + 类型"，以后加"击杀 / 到达 / 对话"都只是多填一条，
// 不用改状态机，也不用给每种任务写一个类。
#pragma once

#include "CoreMinimal.h"
#include "MyQuestTypes.generated.h"

class UMyQuestDefinition;

/** 任务状态。Finished 之后（成功或失败）都不再可接 */
UENUM(BlueprintType)
enum class EMyQuestState : uint8
{
	None       UMETA(DisplayName = "未开始"),
	Active     UMETA(DisplayName = "进行中"),
	Succeeded  UMETA(DisplayName = "成功"),
	Failed     UMETA(DisplayName = "失败")
};

/** 任务类型：决定"进行进度"怎么涨 */
UENUM(BlueprintType)
enum class EMyQuestType : uint8
{
	Collect  UMETA(DisplayName = "收集"),
	Kill     UMETA(DisplayName = "击杀"),
	Reach    UMETA(DisplayName = "到达"),
	Talk     UMETA(DisplayName = "对话")
};

/**
 * 一个任务目标。
 * TargetId 的含义跟着 Type 走：
 *   Collect -> 物品 ID（DA_Item 上的 ItemId）
 *   Kill    -> 敌人 ID
 *   Reach   -> 关卡名
 *   Talk    -> NPC ID
 */
USTRUCT(BlueprintType)
struct FMyQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "任务目标")
	EMyQuestType Type = EMyQuestType::Collect;

	/** 给玩家看的这一条目标描述："收集彼岸花" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "任务目标")
	FText Description;

	/** 要匹配的 ID（见上面的类型说明） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "任务目标")
	FName TargetId;

	/** 需要多少个 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "任务目标", meta = (ClampMin = "1"))
	int32 RequiredCount = 1;

	/**
	 * 勾上 = 接任务时直接按背包里现有的数量算进度（收集任务用）。
	 * 不勾 = 只算"接任务之后捡到的"。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "任务目标")
	bool bCountInventoryOnStart = false;
};

/**
 * 存档用：任务系统的一份完整快照。
 * 单独做成结构体（而不是散在 SaveGame 里），是为了让任务子系统自己负责"打包/解包"，
 * 存档系统不需要知道任务内部有哪些私有字段。
 */
USTRUCT(BlueprintType)
struct FMyQuestSaveState
{
	GENERATED_BODY()

	/** 当前在做的任务（没在做 = 空） */
	UPROPERTY(BlueprintReadOnly, Category = "任务存档")
	TObjectPtr<UMyQuestDefinition> ActiveQuest = nullptr;

	/** 每个目标的进度，下标和 ActiveQuest->Objectives 对齐 */
	UPROPERTY(BlueprintReadOnly, Category = "任务存档")
	TArray<int32> ObjectiveProgress;

	/** 接任务的绝对时间（限时任务靠它算剩余秒数） */
	UPROPERTY(BlueprintReadOnly, Category = "任务存档")
	FDateTime StartTime;

	UPROPERTY(BlueprintReadOnly, Category = "任务存档")
	EMyQuestState CurrentState = EMyQuestState::None;

	UPROPERTY(BlueprintReadOnly, Category = "任务存档")
	EMyQuestState LastResult = EMyQuestState::None;

	/** 做完过的任务 ID（读档后照样不能再接） */
	UPROPERTY(BlueprintReadOnly, Category = "任务存档")
	TArray<FName> FinishedQuestIds;
};
