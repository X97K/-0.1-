#include "MyProgressionSubsystem.h"

#include "Engine/DataTable.h"

// 兜底：没配表时的规则（9 境界 × 11 阶，100 起、每阶 +50）
namespace
{
	constexpr int32 FallbackRealmCount = 9;
	constexpr int32 FallbackStageCount = 11;
	constexpr int32 FallbackBaseExp = 100;
	constexpr int32 FallbackExpStep = 50;
}

const FMyRealmDef* UMyProgressionSubsystem::FindRealmDef(int32 InRealmIndex) const
{
	if (!Config)
	{
		return nullptr;
	}

	// DataTable 本质是「行名 → 行」的字典，行与行之间没有先后顺序，
	// 所以不能靠"第几行"去猜境界序号，只能遍历找 RealmIndex 匹配的那一行。
	// 行数很少（9 行），这点开销可以忽略。
	TArray<FMyRealmDef*> Rows;
	Config->GetAllRows<FMyRealmDef>(TEXT("UMyProgressionSubsystem::FindRealmDef"), Rows);

	for (const FMyRealmDef* Row : Rows)
	{
		if (Row && Row->RealmIndex == InRealmIndex)
		{
			return Row;
		}
	}
	return nullptr;
}

int32 UMyProgressionSubsystem::GetRealmCount() const
{
	// 表里有几行就是几个境界；没配表、或表是空的，按 9 个算
	const int32 RowCount = Config ? Config->GetRowMap().Num() : 0;
	return RowCount > 0 ? RowCount : FallbackRealmCount;
}

int32 UMyProgressionSubsystem::GetStageCount() const
{
	const FMyRealmDef* Def = FindRealmDef(RealmIndex);
	return Def ? FMath::Max(1, Def->StageCount) : FallbackStageCount;
}

int32 UMyProgressionSubsystem::GetRequiredExp() const
{
	const FMyRealmDef* Def = FindRealmDef(RealmIndex);
	const int32 BaseExp = Def ? Def->StageBaseExp : FallbackBaseExp;
	const int32 ExpStep = Def ? Def->StageExpStep : FallbackExpStep;

	return FMath::Max(1, BaseExp + ExpStep * FMath::Max(0, StageIndex - 1));
}

FText UMyProgressionSubsystem::MakeStageName(int32 InStageIndex)
{
	// 1~10 阶，11（及以上）叫半步
	static const TCHAR* const StageNames[] =
	{
		TEXT("一阶"), TEXT("二阶"), TEXT("三阶"), TEXT("四阶"), TEXT("五阶"),
		TEXT("六阶"), TEXT("七阶"), TEXT("八阶"), TEXT("九阶"), TEXT("十阶")
	};

	if (InStageIndex >= 1 && InStageIndex <= 10)
	{
		return FText::FromString(StageNames[InStageIndex - 1]);
	}
	return FText::FromString(TEXT("半步"));
}

bool UMyProgressionSubsystem::IsMaxLevel() const
{
	// 最后一个境界的最后一阶（半步）= 满级
	return RealmIndex >= GetRealmCount() - 1 && StageIndex >= GetStageCount();
}

int32 UMyProgressionSubsystem::AddExperience(int32 Amount)
{
	// 0 或负数：静默返回。击杀经验默认 ExpReward = 0，走的就是这条路，不会刷日志
	if (Amount <= 0)
	{
		return 0;
	}

	TotalExp += Amount;

	// 满级后只涨总经验，不再升阶
	if (IsMaxLevel())
	{
		OnExpGained.Broadcast(Amount, GetLevelInfo());
		return Amount;
	}

	CurrentExp += Amount;

	bool bLeveledUp = false;
	int32 Guard = 0;
	while (!IsMaxLevel() && Guard++ < 128)
	{
		const int32 Required = GetRequiredExp();
		if (CurrentExp < Required)
		{
			break;
		}

		// 扣经验、升一阶（可能连升多阶）
		CurrentExp -= Required;
		++StageIndex;
		bLeveledUp = true;

		if (StageIndex > GetStageCount())
		{
			StageIndex = 1;
			++RealmIndex;

			// 越过最后一个境界：夹回"半步"，不再溢出
			if (RealmIndex > GetRealmCount() - 1)
			{
				RealmIndex = GetRealmCount() - 1;
				StageIndex = GetStageCount();
				CurrentExp = 0;
				break;
			}
		}
	}

	if (bLeveledUp)
	{
		OnLevelChanged.Broadcast(GetLevelInfo());
	}

	OnExpGained.Broadcast(Amount, GetLevelInfo());
	return Amount;
}

FMyLevelInfo UMyProgressionSubsystem::GetLevelInfo() const
{
	FMyLevelInfo Info;
	Info.RealmIndex = RealmIndex;
	Info.StageIndex = StageIndex;
	const FMyRealmDef* Def = FindRealmDef(RealmIndex);
	Info.RealmName = (Def && !Def->DisplayName.IsEmpty())
		? Def->DisplayName
		: FText::FromString(FString::Printf(TEXT("境界 %d"), RealmIndex + 1));
	Info.StageName = MakeStageName(StageIndex);
	Info.CurrentExp = CurrentExp;
	Info.TotalExp = TotalExp;

	if (IsMaxLevel())
	{
		Info.ExpToNextStage = 0;
		Info.StageProgress = 1.f;
	}
	else
	{
		const int32 Required = GetRequiredExp();
		Info.ExpToNextStage = FMath::Max(0, Required - CurrentExp);
		Info.StageProgress = Required > 0
			? FMath::Clamp(static_cast<float>(CurrentExp) / static_cast<float>(Required), 0.f, 1.f)
			: 1.f;
	}

	return Info;
}

void UMyProgressionSubsystem::UnlockTitle(FName TitleId)
{
	if (TitleId.IsNone() || Titles.Contains(TitleId))
	{
		return;
	}

	Titles.Add(TitleId);
	OnTitleUnlocked.Broadcast(TitleId);

	UE_LOG(LogTemp, Log, TEXT("[成长] 解锁称号：%s"), *TitleId.ToString());
}

bool UMyProgressionSubsystem::HasTitle(FName TitleId) const
{
	return Titles.Contains(TitleId);
}

TArray<FName> UMyProgressionSubsystem::GetTitles() const
{
	return Titles.Array();
}

void UMyProgressionSubsystem::ResetProgression()
{
	RealmIndex = 0;
	StageIndex = 1;
	CurrentExp = 0;
	TotalExp = 0;
	Titles.Reset();
	AcademyPoints = 0;

	OnLevelChanged.Broadcast(GetLevelInfo());
	OnAcademyPointsChanged.Broadcast(AcademyPoints);
}

void UMyProgressionSubsystem::AddAcademyPoints(int32 Delta)
{
	if (Delta == 0)
	{
		return;
	}

	AcademyPoints = FMath::Max(0, AcademyPoints + Delta);
	OnAcademyPointsChanged.Broadcast(AcademyPoints);

	UE_LOG(LogTemp, Log, TEXT("[学院积分] %+d，当前 %d"), Delta, AcademyPoints);
}

void UMyProgressionSubsystem::RestoreAcademyPoints(int32 InPoints)
{
	AcademyPoints = FMath::Max(0, InPoints);
	OnAcademyPointsChanged.Broadcast(AcademyPoints);

	UE_LOG(LogTemp, Log, TEXT("[学院积分] 读档恢复：%d"), AcademyPoints);
}

void UMyProgressionSubsystem::RestoreState(int32 InRealmIndex, int32 InStageIndex, int32 InCurrentExp, int32 InTotalExp, const TArray<FName>& InTitles)
{
	RealmIndex = FMath::Clamp(InRealmIndex, 0, FMath::Max(0, GetRealmCount() - 1));
	StageIndex = FMath::Clamp(InStageIndex, 1, FMath::Max(1, GetStageCount()));
	CurrentExp = FMath::Max(0, InCurrentExp);
	TotalExp = FMath::Max(0, InTotalExp);

	Titles.Reset();
	for (const FName& TitleId : InTitles)
	{
		if (!TitleId.IsNone())
		{
			Titles.Add(TitleId);
		}
	}

	OnLevelChanged.Broadcast(GetLevelInfo());

	UE_LOG(LogTemp, Log, TEXT("[成长] 读档恢复：境界 %d / 阶 %d / 当前经验 %d / 称号 %d 个"),
		RealmIndex, StageIndex, CurrentExp, Titles.Num());
}
