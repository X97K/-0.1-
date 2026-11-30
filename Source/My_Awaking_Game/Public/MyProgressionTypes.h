// 等级 / 经验系统用的纯数据类型（没有逻辑，只有字段）。
//
// 为什么把类型和逻辑分开放：
//   类型头文件谁都能 include，改字段不会牵动子系统；
//   逻辑在 UMyProgressionSubsystem 里，以后要换算法只动那一个文件。
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "MyProgressionTypes.generated.h"

/**
 * 一个大境界的一行（DataTable 的行结构）。
 * 建表时「行结构」选它，然后一行一个境界，像 Excel 一样填。
 */
USTRUCT(BlueprintType)
struct FMyRealmDef : public FTableRowBase
{
	GENERATED_BODY()

	/**
	 * 第几个大境界，从 0 开始。
	 * 必须填：DataTable 的行没有先后顺序（它本质是「行名 → 行」的字典），
	 * 代码是靠这一列去找对应境界的，不是靠"第几行"。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "境界")
	int32 RealmIndex = 0;

	/** 大境界名字：超凡级 / 领统级 …… */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "境界")
	FText DisplayName;

	/** 这个境界第 1 阶升第 2 阶需要多少经验 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "境界", meta = (ClampMin = "1"))
	int32 StageBaseExp = 100;

	/** 每升一阶，所需经验多多少（第 3 阶 = Base + Step × 2） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "境界", meta = (ClampMin = "0"))
	int32 StageExpStep = 50;

	/** 这个境界有几阶，固定 11（1~10 阶 + 半步） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "境界", meta = (ClampMin = "1"))
	int32 StageCount = 11;
};

/**
 * 等级快照。
 * UI 一次拿到所有要显示的字段，不用自己算"还差多少升级"。
 */
USTRUCT(BlueprintType)
struct FMyLevelInfo
{
	GENERATED_BODY()

	/** 第几个大境界（0 开始） */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	int32 RealmIndex = 0;

	/** 第几阶（1~11，11 = 半步） */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	int32 StageIndex = 1;

	/** 大境界名字（配表没填时是"境界 1"这种兜底名） */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	FText RealmName;

	/** 阶名：一阶 / 二阶 …… / 半步 */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	FText StageName;

	/** 当前这一阶已经攒了多少经验 */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	int32 CurrentExp = 0;

	/** 升下一阶还需要多少经验（已满级时为 0） */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	int32 ExpToNextStage = 0;

	/** 从开局到现在的总经验（排行榜 / 成就用） */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	int32 TotalExp = 0;

	/** 当前阶的进度 0~1，经验条直接用这个，不用在蓝图里做除法 */
	UPROPERTY(BlueprintReadOnly, Category = "等级")
	float StageProgress = 0.f;
};
