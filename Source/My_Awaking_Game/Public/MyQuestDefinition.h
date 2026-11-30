// 任务定义（DataAsset）：一个资产 = 一个任务。
//
// 为什么任务内容全在资产里：
//   以后加新任务只新建资产、摆个触发点，C++ 不用动；
//   任务状态（接了没、进度多少）才放 UMyQuestSubsystem。
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MyQuestTypes.h"
#include "MyQuestDefinition.generated.h"

UCLASS(BlueprintType)
class MY_AWAKING_GAME_API UMyQuestDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 任务 ID：存档按它记"这个任务已经做过了"，留空则退回资产名 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务")
	FName QuestId;

	/** 任务名（追踪面板标题） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务")
	FText Title;

	/** 任务描述 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务")
	FText Description;

	/** 主类型（决定追踪面板按哪套文案显示；目标本身还是看 Objectives） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务")
	EMyQuestType Type = EMyQuestType::Collect;

	/** 所有目标；全部完成 = 任务成功 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务")
	TArray<FMyQuestObjective> Objectives;

	/** 成功给多少经验（默认 1000） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|奖励", meta = (ClampMin = "0"))
	int32 RewardExpOnSuccess = 1000;

	/** 失败给多少经验（默认 100）：成败都进学府，所以失败也给 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|奖励", meta = (ClampMin = "0"))
	int32 RewardExpOnFailure = 100;

	/** 成功时结果界面上的一句话（留空 = 结果界面不显示这句） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|奖励")
	FText SuccessText;

	/** 失败时结果界面上的一句话（留空 = 结果界面不显示这句） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|奖励")
	FText FailureText;

	/** 成功后解锁的称号 ID（留空 = 不解锁） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|奖励")
	FName TitleOnSuccess;

	/** 限时秒数：0 = 不限时；到点自动判失败 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|规则", meta = (ClampMin = "0"))
	int32 TimeLimitSeconds = 0;

	/** 能不能重复接。默认不能（做完一次就消失，不再出现） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|规则")
	bool bRepeatable = false;

	/** 成功时是否回收收集目标（把上交的花从背包扣掉） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "任务|规则")
	bool bConsumeItemsOnFinish = true;

	/** 取有效任务 ID：没填 QuestId 时退回资产名 */
	UFUNCTION(BlueprintPure, Category = "任务")
	FName GetQuestId() const
	{
		return QuestId.IsNone() ? GetFName() : QuestId;
	}
};
