#include "BossGroundZone.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GE_Damage.h"
#include "MyGameplayTags.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ABossGroundZone::ABossGroundZone()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	ZoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ZoneMesh"));
	ZoneMesh->SetupAttachment(SceneRoot);

	// 占位表现：引擎自带的圆柱。不想用就在 BP 子类里换掉（换成带半透明红色材质的圆盘更像"沼泽"）
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		ZoneMesh->SetStaticMesh(CylinderMesh.Object);
	}

	// 只是个视觉，不参与碰撞，免得挡住玩家/子弹
	ZoneMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ZoneMesh->SetGenerateOverlapEvents(false);

	DamageEffectClass = UGE_Damage::StaticClass();
}

void ABossGroundZone::InitZone(float InRadius, float InWarningTime, float InDamage, UAbilitySystemComponent* InSourceASC, int32 InAbilityLevel)
{
	Radius = FMath::Max(1.f, InRadius);
	WarningTime = FMath::Max(0.f, InWarningTime);
	Damage = FMath::Max(0.f, InDamage);
	SourceASC = InSourceASC;
	AbilityLevel = FMath::Max(1, InAbilityLevel);

	// 圆柱基础模型的半径是 50、高度是 100，按目标半径缩放；厚度压扁成一层贴地的圆盘
	if (ZoneMesh)
	{
		const float XY = Radius / 50.f;
		ZoneMesh->SetRelativeScale3D(FVector(XY, XY, 0.02f));
	}
}

void ABossGroundZone::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		Destroy();
		return;
	}

	if (WarningTime > 0.f)
	{
		World->GetTimerManager().SetTimer(ExplodeTimerHandle, this, &ABossGroundZone::Explode, WarningTime, false);
	}
	else
	{
		Explode();
	}
}

void ABossGroundZone::Explode()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		Destroy();
		return;
	}

	UAbilitySystemComponent* Src = SourceASC.Get();
	if (Src && DamageEffectClass && Damage > 0.f)
	{
		// 先在范围里把所有带 ASC 的目标捞出来
		TArray<FOverlapResult> Overlaps;
		FCollisionObjectQueryParams ObjectParams;
		ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

		FCollisionQueryParams QueryParams(FName(TEXT("BossGroundZone")), false, this);
		World->OverlapMultiByObjectType(
			Overlaps,
			GetActorLocation(),
			FQuat::Identity,
			ObjectParams,
			FCollisionShape::MakeSphere(Radius),
			QueryParams);

		FGameplayEffectContextHandle Context = Src->MakeEffectContext();
		Context.AddSourceObject(this);

		const FGameplayEffectSpecHandle Spec = Src->MakeOutgoingSpec(DamageEffectClass, AbilityLevel, Context);
		if (Spec.IsValid())
		{
			// 只走固定伤害：50 就是 50，不吃攻击力倍率
			Spec.Data->SetSetByCallerMagnitude(MyTags::Data_DamageMultiplier.GetTag(), 0.f);
			Spec.Data->SetSetByCallerMagnitude(MyTags::Data_FlatDamage.GetTag(), Damage);
			Spec.Data->SetSetByCallerMagnitude(MyTags::Data_IgnoreDefense.GetTag(), 0.f);

			for (const FOverlapResult& Overlap : Overlaps)
			{
				AActor* Target = Overlap.GetActor();
				if (!Target || Target == this)
				{
					continue;
				}

				UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Target);
				if (!TargetASC)
				{
					continue; // 没有 ASC 的东西打不掉血
				}

				Src->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
			}
		}

		UE_LOG(LogTemp, Log, TEXT("[Boss] 死亡沼泽爆炸：半径 %.0f，伤害 %.0f"), Radius, Damage);
	}

	// 留一点时间给表现（比如闪一下 / 淡出），之后自己销毁
	SetLifeSpan(FMath::Max(0.05f, LingerTime));
}
