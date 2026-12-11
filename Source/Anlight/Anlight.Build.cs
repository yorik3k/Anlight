// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Anlight : ModuleRules
{
	public Anlight(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Anlight",
			"Anlight/Variant_Horror",
			"Anlight/Variant_Horror/UI",
			"Anlight/Variant_Shooter",
			"Anlight/Variant_Shooter/AI",
			"Anlight/Variant_Shooter/UI",
			"Anlight/Variant_Shooter/Weapons",
			"Anlight/Core",
			"Anlight/Core/Characters",
			"Anlight/Core/Health"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
