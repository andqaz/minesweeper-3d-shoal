// Локализация HUD и отрисовка сложных письменностей с помощью шейпера Slate.
#include "Language.h"
#include "ShoalMode.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineFontServices.h"
#include "Fonts/FontCache.h"
#include "Misc/FileHelper.h"

bool Shoal::Languages::Load(const FString &saved)
{
    TArray<FString> lines;
    if (!FFileHelper::LoadFileToStringArray(lines,
                                            *(FPaths::ProjectContentDir() / TEXT("Interface/languages.tsv"))) ||
        lines.Num() < 3)
    {
        UE_LOG(LogTemp, Error, TEXT("Language catalog unavailable"));
        Codes.Add(TEXT("ru"));
        Names.Add(TEXT("Русский"));
        return true;
    }
    lines[0].ParseIntoArray(Codes, TEXT("\t"), false);
    lines[1].ParseIntoArray(Names, TEXT("\t"), false);
    const int key = Codes.IndexOfByKey(TEXT("ru"));
    for (int i = 2; i < lines.Num(); ++i)
    {
        TArray<FString> values;
        lines[i].ParseIntoArray(values, TEXT("\t"), false);
        if (values.Num() != Codes.Num() || !values.IsValidIndex(key))
            continue;
        FString source = values[key];
        Rows.Add(source, MoveTemp(values));
    }
    Current = Codes.IndexOfByKey(saved);
    if (Current >= 0)
        return true;
    Current = FMath::Max(0, Codes.IndexOfByKey(FPlatformMisc::GetDefaultLanguage().Left(2)));
    return false;
}
const FString &Shoal::Languages::Translate(const FString &source) const
{
    const auto *row = Rows.Find(source);
    return row ? (*row)[Current] : source;
}
namespace
{
enum class Script
{
    Latin,
    Arabic,
    Devanagari,
    Bengali,
    Cjk
};
Script Writing(const FString &value)
{
    for (TCHAR c : value)
    {
        if (c >= 0x600 && c < 0x700)
            return Script::Arabic;
        if (c >= 0x900 && c < 0x980)
            return Script::Devanagari;
        if (c >= 0x980 && c < 0xa00)
            return Script::Bengali;
        if (c >= 0x3000 && c <= 0xd7af)
            return Script::Cjk;
    }
    return Script::Latin;
}
TSharedPtr<const FCompositeFont> Typeface(Script script)
{
    static TMap<Script, TSharedPtr<const FCompositeFont>> fonts;
    auto &font = fonts.FindOrAdd(script);
    if (!font)
    {
        FString path = FPaths::ProjectContentDir() / TEXT("Interface");
        FString file = TEXT("notosans.ttf");
        if (script == Script::Bengali)
            file = TEXT("notosansbengali.ttf");
        if (script == Script::Devanagari)
            file = TEXT("notosansdevanagari.ttf");
        if (script == Script::Arabic || script == Script::Cjk)
        {
            path = FPaths::EngineContentDir() / TEXT("Slate/Fonts");
            file =
                script == Script::Arabic ? TEXT("NotoNaskhArabicUI-Regular.ttf") : TEXT("DroidSansFallback.ttf");
        }
        auto family = MakeShared<FCompositeFont>(NAME_None, path / file, EFontHinting::Default,
                                                 EFontLoadingPolicy::LazyLoad);
        // Обозначения клавиш и 3D сохраняют латиницу внутри строки справа налево.
        if (script != Script::Latin)
            family->FallbackTypeface.Typeface.AppendFont(
                NAME_None, FPaths::ProjectContentDir() / TEXT("Interface/notosans.ttf"), EFontHinting::Default,
                EFontLoadingPolicy::LazyLoad);
        font = family;
    }
    return font;
}
} // namespace
void AShoalHUD::Label(const FString &title, float x, float y, float size, FColor color, float limit,
                      LabelStyle style)
{
    const FString &value = Languages.Translate(title);
    if (value.IsEmpty())
        return;
    int pixels = FMath::Clamp(FMath::RoundToInt(size * .67f), 6, 160);
    // Числа поля не требуют сложной вёрстки, их может быть больше тысячи за кадр.
    if (style == LabelStyle::Center && value.IsNumeric())
    {
        FCanvasTextItem item(FVector2D(x, y), FText::FromString(value),
                             FSlateFontInfo(GEngine->GetLargeFont(), pixels, FName(TEXT("Bold"))),
                             FLinearColor::FromSRGBColor(color));
        item.bCentreX = item.bCentreY = true;
        Canvas->DrawItem(item);
        return;
    }
    const auto script = Writing(value);
    FSlateFontInfo font(Typeface(script), script == Script::Arabic ? pixels * 1.2f : float(pixels));
    auto cache = FEngineFontServices::Get().GetFontCache();
    auto direction =
        script == Script::Arabic ? TextBiDi::ETextDirection::RightToLeft : TextBiDi::ETextDirection::LeftToRight;
    auto shaped = cache->ShapeBidirectionalText(value, font, 1.f, direction, ETextShapingMethod::FullShaping);
    FCanvasShapedTextItem item(FVector2D(x, y), shaped, FLinearColor::FromSRGBColor(color));
    const float maxWidth = limit > 0 ? limit : FMath::Min(W - 24 * Scale, 540 * Scale);
    const float ratio = FMath::Min(1.f, maxWidth / FMath::Max(1, shaped->GetMeasuredWidth()));
    item.Scale = FVector2D(ratio, ratio);
    item.bCentreY = true;
    item.bCentreX = style == LabelStyle::Center;
    if (style == LabelStyle::Credits)
    {
        // Общий правый край учитывает ширину глифов после локализации и подгонки.
        item.Position.X = FMath::RoundToFloat(x - shaped->GetMeasuredWidth() * ratio);
        item.bOutlined = true;
        item.OutlineColor = FLinearColor(.002f, .006f, .012f, .82f);
    }
    Canvas->DrawItem(item);
}

// Панель выбора языка. Названия всегда показаны на своих языках.
void AShoalHUD::LanguageMenu(bool click)
{
    float s = Scale, x = W / 2, y = H / 2 + Slide;
    DrawRect(FLinearColor(.001f, .009f, .017f, .5f), 0, 0, W, H);
    Panel(x, y, 284 * s, 284 * s);
    Label(TEXT("S H O A L"), x, y - 242 * s, 31 * s, FColor(255, 207, 110));
    Label(TEXT("Выберите язык"), x, y - 200 * s, 22 * s, FColor(166, 231, 218));
    for (int i = 0; i < Languages.Names.Num(); ++i)
    {
        if (!Button(Languages.Names[i], x + (i % 3 - 1) * 178 * s, y + (-146 + i / 3 * 53) * s, 170, click,
                    Languages.Current == i))
            continue;
        Languages.Current = i;
        Profile->Language = Languages.Codes[i];
        Saved = Profile->Store();
        Page = FirstLanguage ? Screen::Home : Screen::Settings;
        FirstLanguage = false;
        return;
    }
    if (FirstLanguage)
        Label(TEXT("Language  /  Язык  /  Тіл"), x, y + 234 * s, 18 * s, FColor(165, 215, 214));
    else if (Button(TEXT("Назад"), x, y + 234 * s, 230, click))
        Back();
}
