// Зависимости игрового модуля и процедурной геометрии.
using UnrealBuildTool;
/// <summary>Подключает модули движка для всех целевых платформ.</summary>
public class Shoal : ModuleRules {
 /// <summary>Задаёт зависимости выбранной цели сборки.</summary>
 public Shoal(ReadOnlyTargetRules target):base(target){
 PrivateDependencyModuleNames.Add("RenderCore");
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","SlateCore","ProceduralMeshComponent"});
 }
}
