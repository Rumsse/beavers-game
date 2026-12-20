// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Beavers : ModuleRules
{
	public Beavers(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"OnlineSubsystem",
			"OnlineSubsystemUtils",
			"Niagara",
			"UMG",
			"Slate",
			"SlateCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] {
				"UnrealEd",
				"UMGEditor",
				"AssetTools",
				"AssetRegistry"
			});
		}

		PublicIncludePaths.AddRange(new string[] {
			"Beavers",
			"Beavers/Variant_Strategy",
			"Beavers/Variant_Strategy/UI",
			"Beavers/Variant_TwinStick",
			"Beavers/Variant_TwinStick/AI",
			"Beavers/Variant_TwinStick/Gameplay",
			"Beavers/Variant_TwinStick/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
