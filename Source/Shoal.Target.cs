// Цель сборки Unreal для модуля Shoal.
using UnrealBuildTool;
/// <summary>Настройки сборки Game.</summary>
public class ShoalTarget : TargetRules {
 /// <summary>Регистрирует игровой модуль для выбранной платформы.</summary>
 public ShoalTarget(TargetInfo target):base(target){
 Type=TargetType.Game;
 DefaultBuildSettings=BuildSettingsVersion.Latest;
 ExtraModuleNames.Add("Shoal");
 }
}
