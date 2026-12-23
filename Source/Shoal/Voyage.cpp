// Сохранение личных рекордов и применение параметров рендера средствами Unreal.
#include "Voyage.h"
#include "Scene.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
namespace
{
constexpr TCHAR ShoalProfileSlot[] = TEXT("ShoalProfile");
}
UShoalVoyage *UShoalVoyage::Open(UObject *owner)
{
    auto *profile = Cast<UShoalVoyage>(UGameplayStatics::LoadGameFromSlot(ShoalProfileSlot, 0));
    if (!profile)
    {
        profile = NewObject<UShoalVoyage>(owner);
        profile->AutoGraphics = PLATFORM_DESKTOP != 0;
    }
    profile->Columns = FMath::Clamp(profile->Columns, 5, 40);
    profile->Rows = FMath::Clamp(profile->Rows, 5, 30);
    profile->Bombs = FMath::Clamp(profile->Bombs, 1, profile->Rows * profile->Columns - 9);
    profile->ThemeIndex = FMath::Clamp(profile->ThemeIndex, 0, int(Shoal::Biome::Steppe));
    profile->Detail = FMath::Clamp(profile->Detail, 0, 3);
    profile->Shadows = FMath::Clamp(profile->Shadows, 0, 3);
    profile->Resolution = FMath::Clamp(profile->Resolution, 60, 100);
    profile->MusicVolume = FMath::Clamp(profile->MusicVolume, 0, 100);
    profile->EffectsVolume = FMath::Clamp(profile->EffectsVolume, 0, 100);
    profile->EnvironmentVolume = FMath::Clamp(profile->EnvironmentVolume, 0, 100);
    profile->Limit = FMath::Clamp(profile->Limit, 0, 240);
    return profile;
}
FString UShoalVoyage::Key(int w, int h, int mines)
{
    return FString::Printf(TEXT("%d × %d   /   %d мин"), w, h, mines);
}
FString UShoalVoyage::Duration(int millis)
{
    return FString::Printf(TEXT("%02d:%02d.%02d"), millis / 60000, millis / 1000 % 60, millis / 10 % 100);
}
bool UShoalVoyage::Store()
{
    return UGameplayStatics::SaveGameToSlot(this, ShoalProfileSlot, 0);
}
bool UShoalVoyage::Win(const FString &layout, double seconds)
{
    FShoalScore entry;
    entry.Layout = layout;
    entry.Day = FDateTime::Now().ToString(TEXT("%d.%m.%Y"));
    entry.Millis = FMath::Max(0, FMath::RoundToInt(seconds * 1000));
    const bool best = !Scores.ContainsByPredicate(
        [&](const FShoalScore &previous) { return previous.Layout == layout && previous.Millis <= entry.Millis; });
    Scores.Add(entry);
    Scores.StableSort([](const FShoalScore &a, const FShoalScore &b) { return a.Millis < b.Millis; });
    int rank = 0;
    for (int i = 0; i < Scores.Num(); i++)
    {
        if (Scores[i].Layout == layout && ++rank > 5)
        {
            Scores.RemoveAt(i);
            break;
        }
    }
    return best;
}
void UShoalVoyage::Apply() const
{
    auto *settings = GEngine->GetGameUserSettings();
    if (!settings)
        return;
    settings->SetShadowQuality(Shadows);
    settings->SetAntiAliasingQuality(Detail);
    settings->SetVisualEffectQuality(Detail);
    settings->SetPostProcessingQuality(Detail);
    settings->SetReflectionQuality(Detail);
    settings->SetTextureQuality(Detail);
    settings->SetResolutionScaleValueEx(Resolution);
    settings->SetFrameRateLimit(Limit);
    settings->SetVSyncEnabled(Sync);
    settings->ApplyNonResolutionSettings();
}
