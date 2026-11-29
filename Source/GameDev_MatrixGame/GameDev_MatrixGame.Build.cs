// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class GameDev_MatrixGame : ModuleRules
{
	public GameDev_MatrixGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"PhysicsCore",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"GameDev_MatrixGame",
			"GameDev_MatrixGame/Variant_Platforming",
			"GameDev_MatrixGame/Variant_Platforming/Animation",
			"GameDev_MatrixGame/Variant_Combat",
			"GameDev_MatrixGame/Variant_Combat/AI",
			"GameDev_MatrixGame/Variant_Combat/Animation",
			"GameDev_MatrixGame/Variant_Combat/Gameplay",
			"GameDev_MatrixGame/Variant_Combat/Interfaces",
			"GameDev_MatrixGame/Variant_Combat/UI",
			"GameDev_MatrixGame/Variant_SideScrolling",
			"GameDev_MatrixGame/Variant_SideScrolling/AI",
			"GameDev_MatrixGame/Variant_SideScrolling/Gameplay",
			"GameDev_MatrixGame/Variant_SideScrolling/Interfaces",
			"GameDev_MatrixGame/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
