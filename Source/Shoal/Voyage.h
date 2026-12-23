// Профиль игрока Shoal для локальных результатов и пользовательских настроек.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Voyage.generated.h"

/// Результат одной выигранной партии. Порядок мест определяется временем в миллисекундах.
USTRUCT()
struct FShoalScore
{
    GENERATED_BODY()
    UPROPERTY()
    FString Layout;
    UPROPERTY()
    FString Day;
    UPROPERTY()
    int32 Millis = 0;
};

/// Локальное хранилище графики и пяти лучших времён на каждой конфигурации поля.
UCLASS()
class UShoalVoyage : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY()
    TArray<FShoalScore> Scores;
    UPROPERTY()
    FString Language;
    UPROPERTY()
    int32 Columns = 9;
    UPROPERTY()
    int32 Rows = 9;
    UPROPERTY()
    int32 Bombs = 10;
    UPROPERTY()
    int32 ThemeIndex = 0;
    UPROPERTY()
    int32 MusicVolume = 40;
    UPROPERTY()
    int32 EffectsVolume = 80;
    UPROPERTY()
    int32 EnvironmentVolume = 55;
    UPROPERTY()
    int32 Detail = PLATFORM_ANDROID || PLATFORM_IOS ? 1 : 2;
    UPROPERTY()
    int32 Shadows = 2;
    UPROPERTY()
    int32 Limit = 60;
    UPROPERTY()
    int32 Resolution = 100;
    UPROPERTY()
    bool Sync = false;
    UPROPERTY()
    bool Shake = true;
    /// Старые сохранения остаются в ручном режиме до явного выбора автонастройки.
    UPROPERTY()
    bool AutoGraphics = false;
    UPROPERTY()
    FString GraphicsDevice;
    /// Измеряет CPU и GPU на настольных платформах. При сбое оставляет прежнее качество.
    bool DetectGraphics();
    /// Читает профиль платформы или создаёт новый для первого запуска.
    static UShoalVoyage *Open(UObject *owner);
    /// Сохраняет профиль и возвращает результат операции платформы.
    bool Store();
    /// Добавляет время в пятёрку поля. Возвращает true для первой победы или улучшения лучшего времени.
    bool Win(const FString &layout, double seconds);
    /// Применяет параметры рендера и ограничитель кадров к активному процессу.
    void Apply() const;
    /// Возвращает ключ отдельного зачёта с размерами и числом мин.
    static FString Key(int w, int h, int mines);
    /// Преобразует время в минуты, секунды и сотые для игрового интерфейса.
    static FString Duration(int millis);
};
