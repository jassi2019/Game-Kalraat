// Copyright StormBreaker Games. All Rights Reserved.

using UnrealBuildTool;

public class StormBreaker : ModuleRules
{
    public StormBreaker(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        IWYUSupport = IWYUSupport.Full;

        // Module uses flat folder layout (no Public/Private split)
        PublicIncludePaths.Add(ModuleDirectory);
        PrivateIncludePaths.Add(ModuleDirectory);

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore",
            "EnhancedInput",
            "GameplayAbilities",
            "GameplayTags",
            "GameplayTasks",
            "UMG",
            "SlateCore",
            "Slate",
            "Niagara",
            "PhysicsCore",
            "ChaosVehicles",
            "NavigationSystem",
            "AIModule",
            "OnlineSubsystem",
            "OnlineSubsystemUtils",
            "NetCore",
            "Water",
            "PCG",
            "RenderCore"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "OnlineSubsystemEOS",
            "HTTP",
            "Json",
            "JsonUtilities"
        });

        // Editor-only dependencies for commandlets and asset import
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new string[]
            {
                "UnrealEd",
                "AssetTools",
                "EditorScriptingUtilities",
                "Landscape",
                "MaterialEditor"
            });
        }
    }
}
