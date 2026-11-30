// Fill out your copyright notice in the Description page of Project Settings.

#include "My_Awaking_Game.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE( FDefaultGameModuleImpl, My_Awaking_Game, "My_Awaking_Game" );

#if WITH_EDITOR
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "HAL/IConsoleManager.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

// 编辑器小工具：把骨骼网格的骨架换成另一具。
//
// 为什么要在 C++ 里写这一条：
//   UE5 把 USkeletalMesh::Skeleton 声明成了 VisibleAnywhere（SkeletalMesh.h 第 597 行），
//   所以细节面板里那一格永远是灰的；Python 的 set_editor_property 也会被拒（readonly），
//   而 SkeletalMesh 又没有把 SetSkeleton 暴露给 Python。
//   只剩 C++ 能调 USkeletalMesh::SetSkeleton，于是包成一条控制台命令，改一次就够。
//
// 用法（在输出日志底部的 Cmd 里执行，改完按 Ctrl+S 保存）：
//   My.ReassignSkeleton /Game/Frank_RPG_Fighter/Skeletal_Meshes/Frank_RPG_Fighter_SkeletalMeshes /Game/Frank_RPG_Mage/Skeletal_Meshes/Frank_RPG_Mage_Skeleton
static void MyReassignSkeletonCommand(const TArray<FString>& Args)
{
	if (Args.Num() < 2)
	{
		UE_LOG(LogTemp, Warning, TEXT("用法: My.ReassignSkeleton <骨骼网格路径> <新骨架路径>"));
		return;
	}

	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Args[0]);
	USkeleton* NewSkeleton = LoadObject<USkeleton>(nullptr, *Args[1]);
	if (!Mesh || !NewSkeleton)
	{
		UE_LOG(LogTemp, Error, TEXT("路径没对上：第一个参数要骨骼网格资产，第二个参数要骨架资产"));
		return;
	}

	Mesh->Modify();
	Mesh->SetSkeleton(NewSkeleton);
	Mesh->PostEditChange();
	Mesh->GetOutermost()->MarkPackageDirty();

	UE_LOG(LogTemp, Display, TEXT("%s 的骨架已改为 %s，按 Ctrl+S 保存即可"), *Mesh->GetName(), *NewSkeleton->GetName());
}

static FAutoConsoleCommand GMyReassignSkeletonCommand(
	TEXT("My.ReassignSkeleton"),
	TEXT("把骨骼网格的骨架换成另一具。用法: My.ReassignSkeleton <骨骼网格路径> <新骨架路径>"),
	FConsoleCommandWithArgsDelegate::CreateStatic(&MyReassignSkeletonCommand));
#endif
