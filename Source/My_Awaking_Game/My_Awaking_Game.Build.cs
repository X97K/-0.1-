// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class My_Awaking_Game : ModuleRules
{
	public My_Awaking_Game(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		// AIModule：行为树节点（BTTask / BTService）、AIController、Blackboard 都在这个模块里。
		// 注意：UE5 里 BehaviorTree 不是一个单独模块，它就在 AIModule 里，所以只加 AIModule 就够。
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "GameplayAbilities", "GameplayTags", "GameplayTasks", "AIModule" });

		PrivateDependencyModuleNames.AddRange(new string[] {  });

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
