using UnrealBuildTool;

public class SignalMazeEditorTarget : TargetRules
{
    public SignalMazeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SignalMaze");
    }
}