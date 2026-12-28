// Игровой режим запускает сцену и интерфейс без привязки к конкретной карте.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Scene.h"
#include "Orbit.h"
#include "Language.h"
#include "MusicPlayer.h"
#include "Voyage.h"
#include "ShoalMode.generated.h"
/// Настраивает одиночную игру без персонажа.
UCLASS()
class AShoalMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    /// Назначает игровой интерфейс при создании режима.
    AShoalMode();
};
/// Координирует камеру, ввод и отображение локального поля.
UCLASS()
class AShoalHUD : public AHUD
{
    GENERATED_BODY()
public:
    /// Создаёт освещение, камеру и динамические сетки.
    virtual void BeginPlay() override;
    /// Обновляет кадр и обрабатывает локальные действия.
    virtual void DrawHUD() override;

private:
    enum class Screen
    {
        Play,
        Home,
        Field,
        Settings,
        Language,
        Audio,
        Graphics,
        Controls,
        Scores,
        Exit
    };
    Screen Page = Screen::Home, Previous = Screen::Play;
    Shoal::Languages Languages;
    FString Version;
    bool FirstLanguage = false;
    void LanguageMenu(bool click);
    void LocaleTour();
    void GalleryFrame();
    double GalleryStart = -1;
    TArray<float> Heat;
    int ButtonIndex = 0, Focus = -1;
    bool Confirm = false;
    double PageTime = 0;
    float Slide = 0;
    void Plate(float x, float y, float half, float height, float bevel, FLinearColor color);
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Emblems;
    bool EmblemsLoaded = false;
    static int32 EmblemIndex(const FString &key);
    void Emblem(int32 index, float x, float y, float size);
    void Panel(float x, float y, float half, float height);
    Shoal::Orbit Orbit;
    FVector2D PinchCenter = FVector2D::ZeroVector;
    double PinchDistance = 0;
    bool MultiTouch = false;
    UPROPERTY()
    TObjectPtr<UShoalVoyage> Profile;
    bool Saved = true, Dragging = false, Panning = false, HasMatch = false;
    int Category = 0;
    FVector2D LastPointer = FVector2D::ZeroVector;
    Shoal::Scene Scene;
    UPROPERTY()
    TObjectPtr<class UShoalDiorama> Surroundings;
    UPROPERTY()
    TObjectPtr<class ACameraActor> View;
    UPROPERTY()
    TObjectPtr<class UPointLightComponent> Flash;
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Board;
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> GridSurface;
    Shoal::TerrainState DrawnTerrain;
    Shoal::Mesh LandscapeBuffer;
    FIntVector WaterGrid = FIntVector::ZeroValue;
    Shoal::Mesh EffectBuffer, SmokeBuffer, FlagBuffer;
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Ground;
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Fx;
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Smoke;
    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Cloth;
    void SavePreferences();
    UPROPERTY()
    TObjectPtr<class UAudioComponent> Ambience;
    UPROPERTY()
    TArray<TObjectPtr<class USoundWave>> Sounds;
    TOptional<Shoal::Biome> LoadedBiome;
    double LastSplash = -10;
    double SoundAt = -10, FlashAt = -10;
    double Elapsed = 0, PressTime = 0, LastFrame = -1;
    float Scale = 1, W = 0, H = 0;
    bool Pressed = false, FlagMode = false, Touch = false;
    FVector2D Start, Pointer;
    int Columns = 9, Rows = 9, Bombs = 10;
    TUniquePtr<Shoal::Scene> BeforeLesson;
    Shoal::Orbit PriorOrbit;
    double PriorTime = 0, LessonUntil = 0;
    bool PriorMatch = false, PriorFlag = false;
    int LessonIndex = 0;
    double LessonSince = 0, LessonZoom = 1;
    FVector LessonOrigin = FVector::ZeroVector;
    FBox2D LessonBounds = FBox2D(ForceInit);
    /// Интерполирует камеру к окрестности текущей подсказки.
    void LessonCamera(double span, double &tilt);
    FString LessonMessage;
    void StartLesson();
    void LeaveLesson();
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> TargetRing;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> ClueRing;
    void DrawLessonFocus();
    /// Рисует реплику наставника и увеличенную схему соседей выбранной цифры.
    void LessonBubble();
    void LessonPanel(bool click, bool mark);
    void Restart();
    void Input(double dt);
    int TourStep = 0;
    void Tour();
    void MineTour();
    void WindTour();
    void LessonTour();
    void Back();
    void MenuPage(bool click);
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> FinaleSound;
    void DrawFinale();
    void ResultPanel(bool click);
    void MineCounter();
    Shoal::MusicPlayer Music;
    void AudioSettings(bool click);
    bool MixerDirty = false;
    void Graphics(bool click);
    void VideoOptions(bool click);
    int PreviousMode = 0;
    FIntPoint PreviousSize = FIntPoint::ZeroValue;
    int PendingMode = -1;
    FIntPoint PendingSize = FIntPoint::ZeroValue;
    double ConfirmUntil = 0;
    void FinishDisplay(bool keep);
    void SettingsTour();
    void MatchTour();
    void Records(bool click);
    bool Button(const FString &text, float x, float y, float width, bool click, bool active = false);
    void Compass(float x, float y, float radius);
    void Camera(double span, double age);
    void Action(int index, bool mark);
    void Frame();
    void Interface(bool click, bool mark);
    enum class LabelStyle
    {
        Center,
        Credits
    };
    void Label(const FString &title, float x, float y, float size, FColor color, float limit = 0,
               LabelStyle style = LabelStyle::Center);
};
