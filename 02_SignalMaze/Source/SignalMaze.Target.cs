using UnrealBuildTool;

public class SignalMazeTarget : TargetRules
{
    public SignalMazeTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("SignalMaze");
    }
}