// Общая с Web таблица переводов. Строка русского интерфейса служит ключом,
// а код языка в профиле не зависит от позиции в списке.
#pragma once
#include "CoreMinimal.h"

namespace Shoal
{
/// Каталог текстов и самоназваний языков в порядке отображения.
struct Languages
{
    TArray<FString> Codes, Names;
    int Current = 0;
    /// Читает таблицу из пакета и восстанавливает выбор. Возвращает false для первого запуска.
    bool Load(const FString &saved);
    /// Возвращает перевод или исходный текст для чисел и неизменяемых надписей.
    const FString &Translate(const FString &source) const;

private:
    TMap<FString, TArray<FString>> Rows;
};
} // namespace Shoal
