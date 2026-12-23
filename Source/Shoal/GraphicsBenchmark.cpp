// Автоподбор параметров профиля SHOAL по результатам теста производительности Unreal.
// Повторный запуск на прежнем компьютере использует сохранённый результат.
#include "Voyage.h"
#include "Scalability.h"

bool UShoalVoyage::DetectGraphics()
{
#if PLATFORM_DESKTOP
    const FString device = FPlatformMisc::GetPrimaryGPUBrand() + TEXT(" / ") + FPlatformMisc::GetCPUBrand();
    if (AutoGraphics && !GraphicsDevice.IsEmpty() && GraphicsDevice == device)
        return false;

    constexpr uint32 WorkScale = 3;
    const auto result = Scalability::BenchmarkQualityLevels(WorkScale);
    if (!(result.CPUBenchmarkResults > 0 && result.GPUBenchmarkResults > 0))
    {
        UE_LOG(LogTemp, Warning, TEXT("SHOAL benchmark unavailable, keeping current quality"));
        return false;
    }
    Detail = FMath::Clamp(FMath::Min(result.EffectsQuality, result.PostProcessQuality), 0, 3);
    Shadows = FMath::Clamp(result.ShadowQuality, 0, 3);
    Resolution = 100;
    GraphicsDevice = device;
    AutoGraphics = true;
    UE_LOG(LogTemp, Display, TEXT("SHOAL Auto: %s CPU %.1f GPU %.1f detail %d shadows %d"), *device,
           result.CPUBenchmarkResults, result.GPUBenchmarkResults, Detail, Shadows);
    return true;
#else
    return false;
#endif
}
