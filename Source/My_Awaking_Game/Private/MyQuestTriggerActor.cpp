#include "MyQuestTriggerActor.h"

#include "Components/BoxComponent.h"
#include "MyPlayerBase.h"
#include "MyQuestDefinition.h"
#include "MyQuestSubsystem.h"

AMyQuestTriggerActor::AMyQuestTriggerActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	SetRootComponent(TriggerBox);
	TriggerBox->SetBoxExtent(FVector(200.f, 200.f, 120.f));
	TriggerBox->SetCollisionProfileName(TEXT("Trigger"));
	TriggerBox->SetGenerateOverlapEvents(true);
}

void AMyQuestTriggerActor::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AMyQuestTriggerActor::HandleBeginOverlap);
	}
}

void AMyQuestTriggerActor::HandleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (bTriggerOnce && bTriggered)
	{
		return;
	}

	AMyPlayerBase* Player = Cast<AMyPlayerBase>(OtherActor);
	if (!Player)
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	UMyQuestSubsystem* Quest = GameInstance ? GameInstance->GetSubsystem<UMyQuestSubsystem>() : nullptr;
	if (!Quest || !QuestDefinition)
	{
		return;
	}

	// 接成功才算触发：如果玩家已经做过这个任务，StartQuest 会返回 false，这里也就不会再触发
	if (!Quest->StartQuest(QuestDefinition))
	{
		return;
	}

	bTriggered = true;
	OnTriggered(Player);
}
