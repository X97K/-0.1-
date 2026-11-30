#include "MyBossSwampAbility.h"

#include "BossGroundZone.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "MyGameplayTags.h"

UMyBossSwampAbility::UMyBossSwampAbility()
{
	MyCooldownTags.AddTag(MyTags::Cooldown_Boss_Swamp.GetTag());

	// 本技能不直接打人，伤害全部由地面区域结算
	DamageMultiplier = 0.f;
	FlatDamage = 0.f;
	HitRadius = 0.f;
	bHitAllTargetsInRadius = false;

	CooldownDuration = 20.f;

	// 技能本身很快就结束，真正撑住场面的是那块区域的预警时间
	ActionHoldTime = 0.5f;

	// 玩家带 State.Team.Ally，Boss 要打他必须开这个开关
	bCanHitAllies = true;

	ZoneClass = ABossGroundZone::StaticClass();
}

void UMyBossSwampAbility::ExecuteHit()
{
	UWorld* World = GetWorld();
	AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!World || !Avatar)
	{
		return;
	}

	// 找离 Boss 最近的玩家（单机就是 0 号玩家）
	AActor* Target = FindClosestTarget(TargetSearchRadius, /*bIncludeAllies=*/true);
	if (!Target)
	{
		Target = UGameplayStatics::GetPlayerPawn(this, 0);
	}
	if (!Target)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Boss] 死亡沼泽：找不到玩家，区域没放出来"));
		return;
	}

	// 在目标脚下随机偏一点，制造"身边随机出现一块区域"的感觉
	const FVector Base = Target->GetActorLocation();
	const FVector RandomDir = FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0.f).GetSafeNormal();
	const FVector Offset = RandomDir * FMath::FRandRange(0.f, RandomOffsetRadius);

	FVector SpawnLocation = Base + Offset;
	SpawnLocation.Z = Base.Z;	// 和玩家同高，圆盘才贴地

	// 三目表达式里 TSubclassOf 和 UClass* 混用会让编译器不知道取哪个类型（C2445），所以分开写
	TSubclassOf<ABossGroundZone> ClassToSpawn = ZoneClass;
	if (!ClassToSpawn)
	{
		ClassToSpawn = ABossGroundZone::StaticClass();
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, SpawnLocation);

	// 必须用「延迟生成」：普通 SpawnActor 会立刻走 BeginPlay 开始倒计时，
	// InitZone 里的半径 / 预警时间就来不及生效了。延迟生成 → 先初始化 → 再 FinishSpawning 进游戏。
	ABossGroundZone* Zone = World->SpawnActorDeferred<ABossGroundZone>(
		ClassToSpawn,
		SpawnTransform,
		Avatar,
		nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Zone)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Boss] 死亡沼泽：区域 Actor 生成失败"));
		return;
	}

	Zone->InitZone(SwampRadius, WarningTime, SwampDamage, GetAbilitySystemComponentFromActorInfo(), GetAbilityLevel());
	Zone->FinishSpawning(SpawnTransform);

	UE_LOG(LogTemp, Log, TEXT("[Boss] 死亡沼泽：已在 %s 身边放下区域（半径 %.0f，伤害 %.0f，预警 %.1f 秒）"),
		*Target->GetName(), SwampRadius, SwampDamage, WarningTime);
}
