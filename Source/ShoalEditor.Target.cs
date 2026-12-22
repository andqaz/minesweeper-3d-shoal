// Цель сборки Unreal для модуля Shoal.
using UnrealBuildTool;
/// <summary>Настройки сборки Editor.</summary>
public class ShoalEditorTarget : TargetRules {
 /// <summary>Регистрирует игровой модуль для выбранной платформы.</summary>
 public ShoalEditorTarget(TargetInfo target):base(target){
 Type=TargetType.Editor;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("Shoal");
 }
}
