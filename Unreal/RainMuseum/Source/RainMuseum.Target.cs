using UnrealBuildTool;

public class RainMuseumTarget : TargetRules
{
    public RainMuseumTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("RainMuseum");
    }
}
