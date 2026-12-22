// Состояние орбитальной камеры с плавным переходом к выбранному ракурсу.
#pragma once
#include "CoreMinimal.h"
namespace Shoal
{
/// Управляет расстоянием, углами обзора и смещением центра относительно поля.
struct Orbit
{
    double zoom = 1, targetZoom = 1, yaw = 0, targetYaw = 0, pitch = 0, targetPitch = 0;
    FVector focus = FVector::ZeroVector;
    FVector anchor = FVector::ZeroVector;
    static constexpr double HalfFov = 19.5;

    /// Возвращает наклон камеры в градусах с учётом ориентации экрана.
    double tilt(bool portrait) const
    {
        return portrait ? FMath::Clamp(78. + pitch, 52., 88.) : FMath::Clamp(62. + pitch, 34., 88.);
    }

    /// Пересекает луч из экранной точки с полем при единичном масштабе.
    FVector offset(FVector2D pixel, double width, double height, double span) const
    {
        const double angle = FMath::DegreesToRadians(tilt(width < height));
        const double y = (.5 * height - pixel.Y) / width;
        const double depth = 1 - 2 * y * tan(FMath::DegreesToRadians(HalfFov)) / tan(angle);
        const FVector forward = FRotator(0, yaw, 0).Vector();
        const FVector right = FVector::UpVector ^ forward;
        return (right * (pixel.X / width - .5) + forward * (y / sin(angle))) * (span / FMath::Max(.15, depth));
    }

    /// Переносит точку под прежним центром щипка к новому центру без запаздывания.
    void pinch(FVector from, FVector to, double ratio)
    {
        targetZoom = FMath::Clamp(zoom * ratio, .63, 3.7);
        focus += from / zoom - to / targetZoom;
        zoom = targetZoom;
        anchor = FVector::ZeroVector;
    }
    /// Интерполирует положение с шагом dt в секундах.
    void advance(double dt)
    {
        const double weight = 1 - exp(-16 * dt);
        const double previous = zoom;
        zoom += (targetZoom - zoom) * weight;
        if (zoom != previous)
            focus += anchor * (1 / previous - 1 / zoom);
        yaw += (targetYaw - yaw) * weight;
        pitch += (targetPitch - pitch) * weight;
    }
    /// Возвращает базовый ракурс, выбирая кратчайшее вращение.
    void reset()
    {
        targetYaw = yaw - FRotator::NormalizeAxis(yaw);
        targetPitch = 0;
        targetZoom = 1;
        anchor = FVector::ZeroVector;
        focus = FVector::ZeroVector;
    }
};
} // namespace Shoal
