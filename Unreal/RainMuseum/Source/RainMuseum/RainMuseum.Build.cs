using UnrealBuildTool;

public class RainMuseum : ModuleRules
{
    public RainMuseum(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {"Core", "CoreUObject", "Engine", "InputCore", "CinematicCamera", "LevelSequence", "MovieScene", "Slate", "SlateCore", "ImageCore", "HTTP", "Json"});
    }
}
