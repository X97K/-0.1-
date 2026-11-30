#include "MyPickupActor.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "MyInventorySubsystem.h"
#include "MyItemDefinition.h"
#include "MyPlayerBase.h"
#include "MyQuestSubsystem.h"
#include "TimerManager.h"

AMyPickupActor::AMyPickupActor()
{
	PrimaryActorTick.bCanEverTick = false;

	// 球体当根：碰撞范围就是"靠近多少距离能捡"
	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	SetRootComponent(PickupSphere);
	PickupSphere->InitSphereRadius(120.f);

	// 显式写死碰撞响应：只和 Pawn 重叠，不依赖蓝图里的碰撞预设
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupSphere->SetGenerateOverlapEvents(true);

	// 模型不吃碰撞，只负责好看
	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	PickupMesh->SetupAttachment(PickupSphere);
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMyPickupActor::BeginPlay()
{
	Super::BeginPlay();

	if (PickupSphere)
	{
		PickupSphere->OnComponentBeginOverlap.AddDynamic(this, &AMyPickupActor::HandleBeginOverlap);
	}

	// 距离兜底：球体碰撞如果没触发（位置/预设被改坏），靠这个仍能捡
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			ProximityTimerHandle, this, &AMyPickupActor::CheckProximityPickup, 0.25f, true);
	}
}

void AMyPickupActor::HandleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	// 只让玩家捡：NPC / 怪物踩过去不算
	AMyPlayerBase* Player = Cast<AMyPlayerBase>(OtherActor);
	UE_LOG(LogTemp, Log, TEXT("[拾取] 触发：拾取物=%s，碰到=%s，是否玩家=%s"),
		*GetName(),
		OtherActor ? *OtherActor->GetName() : TEXT("空"),
		Player ? TEXT("是") : TEXT("否"));

	if (!Player)
	{
		UE_LOG(LogTemp, Warning, TEXT("[拾取] 跳过：%s 不是 AMyPlayerBase（检查玩家 Pawn 类）"),
			OtherActor ? *OtherActor->GetName() : TEXT("空"));
		return;
	}

	TryPickup(Player);
}

void AMyPickupActor::CheckProximityPickup()
{
	if (bPickedUp)
	{
		return;
	}

	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	AMyPlayerBase* Player = Cast<AMyPlayerBase>(Pawn);
	if (!Player)
	{
		return;
	}

	// 用球体的实际半径（蓝图里调过也认），再加 60cm 容差抵消胶囊半径
	const float Radius = PickupSphere ? PickupSphere->GetScaledSphereRadius() : 120.f;
	if (FVector::Dist(Player->GetActorLocation(), GetActorLocation()) <= Radius + 60.f)
	{
		UE_LOG(LogTemp, Log, TEXT("[拾取] 距离检测命中：%s"), *GetName());
		TryPickup(Player);
	}
}

void AMyPickupActor::TryPickup(AMyPlayerBase* Player)
{
	if (bPickedUp || !Player)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UMyInventorySubsystem* Inventory = GameInstance ? GameInstance->GetSubsystem<UMyInventorySubsystem>() : nullptr;
	UMyQuestSubsystem* Quest = GameInstance ? GameInstance->GetSubsystem<UMyQuestSubsystem>() : nullptr;

	// 任务没接：直接忽略（不提示、不消失）
	if (bRequireQuestActive && (!Quest || !Quest->IsQuestActive()))
	{
		UE_LOG(LogTemp, Warning, TEXT("[拾取] 跳过：没有进行中的任务（bRequireQuestActive=true）"));
		return;
	}

	if (!ItemDefinition || !Inventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("[拾取] 跳过：ItemDefinition=%s，Inventory=%s"),
			ItemDefinition ? TEXT("有效") : TEXT("空"),
			Inventory ? TEXT("有效") : TEXT("空"));
		return;
	}

	// 纳戒满：AddItem 返回 0，物品留在原地，只提示
	const int32 Added = Inventory->AddItem(ItemDefinition, Count);
	if (Added <= 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[拾取] 跳过：背包已满（%d/%d 格）"),
			Inventory->GetSlots().Num(), Inventory->GetMaxSlots());
		OnInventoryFull(Player);
		return;
	}

	// 标记已捡，停掉距离检测，避免同一帧重复进背包
	bPickedUp = true;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ProximityTimerHandle);
	}

	// 通知任务：收集目标靠这一步涨进度
	if (Quest && Quest->IsQuestActive())
	{
		Quest->ReportProgress(ItemDefinition->GetItemId(), Added);
	}

	UE_LOG(LogTemp, Log, TEXT("[拾取] 成功：%s x%d"), *ItemDefinition->GetItemId().ToString(), Added);

	// 表现交给蓝图
	OnPickedUp(Player);

	if (bDestroyOnPickup)
	{
		Destroy();
	}
}
