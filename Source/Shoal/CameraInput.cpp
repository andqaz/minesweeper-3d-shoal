// Разделяет жесты навигации и ходы. Управляет проекцией игрового поля и вращением камеры.
#include "ShoalMode.h"
#include "Lesson.h"
#include "Camera/CameraActor.h"

void AShoalHUD::Camera(double span, double age)
{
    const double recoil = Profile->Shake && age < 3 ? .21 * (1 - exp(-20 * age)) * exp(-1.65 * age) : 0;
    const double projection = 2 * tan(FMath::DegreesToRadians(Shoal::Orbit::HalfFov));
    double distance = span * (1 + recoil) / (projection * Orbit.zoom);
    double shake = Profile->Shake && age < 1 ? exp(-5 * age) * span * .019 : 0;
    double tilt = Orbit.tilt(W < H);
    if (BeforeLesson)
    {
        LessonCamera(span, tilt);
        distance = span / (projection * Orbit.zoom);
    }
    FRotator rotation(-tilt, Orbit.yaw, 0);
    Scene.cameraRotation = rotation;
    View->SetActorLocationAndRotation(Orbit.focus - rotation.Vector() * distance +
                                          FVector(shake * sin(age * 112), shake * cos(age * 87), 0),
                                      rotation);
}

void AShoalHUD::LessonCamera(double span, double &tilt)
{
    const int clue = Shoal::Lesson[LessonIndex].clue;
    const bool wide = W >= 1.52f * H;
    const double t = FMath::Clamp((Scene.time - LessonSince) / .78, 0., 1.);
    const double move = t * t * t * (10 + t * (6 * t - 15));
    const double zoom = clue < 0 ? .91 : wide ? 1.64 : 1.37;
    FVector goal = clue < 0 ? FVector::ZeroVector : Scene.center(clue);
    // Освобождаем место для реплики с внешней стороны поля.
    if (wide)
        goal.Y += (clue >= 0 && clue % 5 > 2 ? 1. : -1.) * (clue < 0 ? 145. : 128.);
    else
        goal.X += span / zoom * H / W * .115;
    Orbit.focus = FMath::Lerp(LessonOrigin, goal, move);
    Orbit.zoom = FMath::Lerp(LessonZoom, zoom, move) - .12 * FMath::Square(sin(PI * t));
    Orbit.targetZoom = Orbit.zoom;
    tilt = 80 - 9 * FMath::Square(sin(PI * t));
}

void AShoalHUD::Back()
{
    if (Page == Screen::Play && Scene.showingResults())
    {
        Scene.resultsAt = -1;
        return;
    }
    if (ConfirmUntil > 0)
    {
        FinishDisplay(false);
        return;
    }
    if (Page == Screen::Exit && FirstLanguage)
    {
        Page = Screen::Language;
        return;
    }
    if (Page == Screen::Language)
    {
        Page = FirstLanguage ? Screen::Exit : Screen::Settings;
        return;
    }
    PendingMode = -1;
    if (Page == Screen::Graphics || Page == Screen::Controls || Page == Screen::Audio)
        Page = Screen::Settings;
    else if (Page != Screen::Home)
        Page = Screen::Home;
    else if (HasMatch)
        Page = Screen::Play;
    else
        Page = Screen::Exit;
}

void AShoalHUD::Input(double dt)
{
    auto tapped = [&](FKey key) { return PlayerOwner->WasInputKeyJustPressed(key); };
    auto held = [&](FKey key) { return PlayerOwner->IsInputKeyDown(key); };
    float x = 0, y = 0;
    bool down = false;
    PlayerOwner->GetInputTouchState(ETouchIndex::Touch1, x, y, down);
    float x2 = 0, y2 = 0;
    bool second = false;
    PlayerOwner->GetInputTouchState(ETouchIndex::Touch2, x2, y2, second);
    const bool pair = down && second;
    MultiTouch |= second;
    if (down)
    {
        Pointer = {x, y};
        Touch = true;
    }
    else if (!Touch && !MultiTouch)
    {
        if (PlayerOwner->GetMousePosition(x, y))
            Pointer = {x, y};
        down = held(EKeys::LeftMouseButton) || tapped(EKeys::LeftMouseButton);
    }
    if (tapped(EKeys::Escape))
    {
        if (BeforeLesson)
            LeaveLesson();
        else
            Back();
        Dragging = true;
    }
    if (MultiTouch)
    {
        Touch = true;
        Dragging = true;
        down |= second;
    }
    if (down && !Pressed && !MultiTouch)
    {
        Start = Pointer;
        PressTime = Scene.time;
        Dragging = false;
    }
    const bool navigate = Page == Screen::Play && !BeforeLesson && !Scene.showingResults();
    const double span = FMath::Max(Scene.field.width * 149., Scene.field.height * 169. * W / H);
    if (navigate && pair)
    {
        const FVector2D other(x2, y2);
        const FVector2D center = (Pointer + other) * .5;
        const double gap = FVector2D::Distance(Pointer, other);
        if (PinchDistance >= 8 && gap >= 8)
            Orbit.pinch(Orbit.offset(PinchCenter, W, H, span), Orbit.offset(center, W, H, span),
                        gap / PinchDistance);
        else
        {
            Orbit.targetZoom = Orbit.zoom;
            Orbit.targetPitch = Orbit.pitch;
            Orbit.targetYaw = Orbit.yaw;
        }
        PinchDistance = gap;
        PinchCenter = center;
    }
    else
        PinchDistance = 0;
    if (navigate && !MultiTouch)
    {
        const double factor = span / (W * Orbit.zoom);
        const FVector forward = FRotator(0, Orbit.yaw, 0).Vector();
        const FVector right = FVector::UpVector ^ forward;
        FVector2D delta = Pointer - LastPointer;
        bool middle = held(EKeys::MiddleMouseButton);
        if (middle && Panning)
            Orbit.focus += factor * (delta.Y * forward - delta.X * right);
        Panning = middle;
        if (down && Pressed && Start.Y > 57 * Scale && Start.Y < H - 57 * Scale)
        {
            if (FVector2D::Distance(Start, Pointer) > FMath::Max(5.f, 6 * Scale))
                Dragging = true;
            if (Dragging)
            {
                Orbit.targetYaw -= delta.X * 240 / W;
                Orbit.targetPitch =
                    FMath::Clamp(Orbit.targetPitch + delta.Y * 96 / H, W < H ? -26. : -28., W < H ? 10. : 26.);
            }
        }
        Orbit.focus += factor * H * .65 * dt *
                       ((int(held(EKeys::W)) - int(held(EKeys::S))) * forward +
                        (int(held(EKeys::D)) - int(held(EKeys::A))) * right);
        int steps = int(tapped(EKeys::MouseScrollUp)) - int(tapped(EKeys::MouseScrollDown));
        if (steps)
        {
            Orbit.anchor = Orbit.offset(Pointer, W, H, span);
            Orbit.targetZoom = FMath::Clamp(Orbit.targetZoom * pow(1.17, steps), .63, 3.7);
        }
        if (tapped(EKeys::Home) || tapped(EKeys::F))
            Orbit.reset();
        if (tapped(EKeys::R))
            Restart();
    }
    else
        Panning = false;
    if (Page == Screen::Play && Scene.showingResults() && (tapped(EKeys::R) || tapped(EKeys::Enter)))
        Restart();
    if (BeforeLesson && tapped(EKeys::R))
        StartLesson();
    Orbit.advance(dt);
    if (navigate)
        Orbit.focus = Orbit.focus.GetClampedToMaxSize(FMath::Max(Scene.field.width, Scene.field.height) * 137.);
    bool release = !down && Pressed && !Dragging && FVector2D::Distance(Start, Pointer) < 18 * Scale;
    bool mark = !MultiTouch && Page == Screen::Play && tapped(EKeys::RightMouseButton);
    if (Page != Previous)
    {
        Previous = Page;
        PageTime = Scene.time;
        Heat.Reset();
        Focus = -1;
    }
    if (Page == Screen::Language)
    {
        const int count = Languages.Codes.Num();
        int move = int(tapped(EKeys::Right)) - int(tapped(EKeys::Left)) +
                   3 * (int(tapped(EKeys::Down)) - int(tapped(EKeys::Up)));
        if (move)
            Focus = ((Focus < 0 ? Languages.Current : Focus) + count + move) % count;
        if (tapped(EKeys::Enter) && Focus < 0)
            Focus = Languages.Current;
    }
    const int entries = HasMatch ? 6 : 5;
    if (Page == Screen::Home)
    {
        if (tapped(EKeys::Down))
            Focus = (Focus + 1) % entries;
        if (tapped(EKeys::Up))
            Focus = Focus < 0 ? entries - 1 : (Focus + entries - 1) % entries;
        if (Pointer != LastPointer)
            Focus = -1;
    }
    Confirm = tapped(EKeys::Enter) && (Page == Screen::Home || Page == Screen::Language);
    float fade = FMath::Clamp(float(1 - (Scene.time - PageTime) / .26), 0.f, 1.f);
    Slide = Scale * 42 * fade * fade * fade;
    ButtonIndex = 0;
    Interface(release || mark, mark || (release && Scene.time - PressTime > .45));
    if (MixerDirty && !down)
    {
        Saved = Profile->Store();
        MixerDirty = false;
    }
    Pressed = down;
    LastPointer = Pointer;
    if (!down)
    {
        Touch = false;
        MultiTouch = false;
        Dragging = false;
    }
}
