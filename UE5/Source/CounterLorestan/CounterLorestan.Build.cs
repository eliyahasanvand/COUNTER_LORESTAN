using UnrealBuildTool;

public class CounterLorestan : ModuleRules
{
    public CounterLorestan(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        CppStandard = CppStandardVersion.Cpp20;
        bEnableExceptions = false;
        bEnableUndefinedIdentifierWarnings = false;

        PublicDependencyModuleNames.AddRange(new[]
        {
            "Core", "CoreUObject", "Engine", "InputCore", "AIModule",
            "NavigationSystem", "PhysicsCore", "UMG", "Slate", "SlateCore",
            "ProceduralMeshComponent", "Json", "JsonUtilities"
        });

        PrivateDependencyModuleNames.AddRange(new[]
        {
            "RenderCore", "RHI", "HeadMountedDisplay", "Niagara", "AudioMixer"
        });

        if (Target.Platform == UnrealTargetPlatform.Android)
        {
            PrivateDependencyModuleNames.AddRange(new[] { "AndroidPermission" });
            PublicDefinitions.Add("CL_MOBILE=1");
        }
        else
        {
            PublicDefinitions.Add("CL_MOBILE=0");
        }

        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("UnrealEd");
        }
    }
}
