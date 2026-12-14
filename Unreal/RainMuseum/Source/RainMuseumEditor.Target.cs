using UnrealBuildTool;

public class RainMuseumEditorTarget : TargetRules
{
    public RainMuseumEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("RainMuseum");
    }
}
