using UnrealBuildTool;

public class Tower : ModuleRules
{
	public Tower(ReadOnlyTargetRules Target) : base(Target)
	{
		// Core/ er vanlig C++ uten Unreal, så hver fil bygges for seg og uten felles forhåndskompilert header.
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "AudioMixer" });
	}
}
