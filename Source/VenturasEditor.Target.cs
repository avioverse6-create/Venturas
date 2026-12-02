using UnrealBuildTool;
using System.Collections.Generic;
public class VenturasEditorTarget : TargetRules
{
    public VenturasEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V4;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("Venturas");
    }
}
