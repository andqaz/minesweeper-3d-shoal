// Проверка расстановки для общей модели Unreal и WebAssembly.
// Компилируется отдельно с Source/Shoal/Field.cpp. Читает клетки напрямую,
// чтобы проверять и те партии, которые выиграны сразу после первого хода.
#ifdef NDEBUG
#error FieldCheck requires assertions enabled
#endif
#include "../Source/Shoal/Field.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

namespace
{
using Shoal::Field;

bool protectedCell(int i, int first, int w)
{
    return std::abs(i % w - first % w) <= 1 && std::abs(i / w - first / w) <= 1;
}

void checkBoard(Field &board, int w, int h, int mines, int first, unsigned seed)
{
    assert(board.reset(w, h, mines, seed));
    assert(board.play(first, true) && !board.play(first, false) && !board.started);
    assert(board.play(first, true) && board.play(first, false));
    assert(board.started && board.cells[first].open && board.cells[first].count == 0);
    int total = 0, remaining = 0;
    for (int i = 0; i < w * h; ++i)
    {
        const auto &cell = board.cells[i];
        if (protectedCell(i, first, w))
            assert(!cell.mine && cell.open);
        if (cell.mine)
        {
            ++total;
            assert(!cell.open);
            continue;
        }
        remaining += !cell.open;
        // Пересчитываем подсказки от безопасной клетки, независимо от Field::nearby.
        int count = 0;
        for (int row = std::max(0, i / w - 1); row <= std::min(h - 1, i / w + 1); ++row)
            for (int col = std::max(0, i % w - 1); col <= std::min(w - 1, i % w + 1); ++col)
                count += board.cells[row * w + col].mine;
        assert(cell.count == count);
    }
    assert(total == mines && remaining == board.remaining && board.result == (remaining == 0));
}

void checkDistribution(Field &board, std::mt19937 &seeds)
{
    constexpr int w = 40, h = 30, first = 15 * w + 20;
    constexpr int eligible = w * h - 9, expected = 200;
    std::array<int, w * h> hits{};
    for (int n = 0; n < eligible * expected; ++n)
    {
        assert(board.reset(w, h, 1, seeds()));
        assert(board.play(first, false));
        for (int i = 0; i < w * h; ++i)
            hits[i] += board.cells[i].mine;
    }
    double chi2 = 0;
    for (int i = 0; i < w * h; ++i)
    {
        if (protectedCell(i, first, w))
            assert(hits[i] == 0);
        else
        {
            assert(hits[i] > 0);
            const double delta = hits[i] - expected;
            chi2 += delta * delta / expected;
        }
    }
    // Фиксированный набор входных данных и широкий порог для грубого перекоса.
    const double degrees = eligible - 1;
    std::printf("%d boards, %d eligible cells, chi2 %.2f, df %.0f\n", eligible * expected, eligible, chi2,
                degrees);
    assert(chi2 < degrees + 6 * std::sqrt(2 * degrees));
}
} // namespace

/// Проверяет все размеры, граничные плотности и каждую стартовую позицию на типовых полях.
int main()
{
    Field board;
    std::mt19937 seeds(102);
    int tested = 0;
    for (int w = 5; w <= 40; ++w)
        for (int h = 5; h <= 30; ++h)
        {
            const int area = w * h;
            for (int first : {0, w - 1, area - w, area - 1, w / 2, area - w / 2 - 1, w * (h / 2),
                              w * (h / 2 + 1) - 1, w * (h / 2) + w / 2})
                for (int mines : {1, area / 5, area - 9})
                {
                    checkBoard(board, w, h, mines, first, seeds());
                    ++tested;
                }
        }
    for (auto [w, h, mines] : {std::array{5, 5, 16}, {9, 9, 10}, {16, 16, 40}, {30, 16, 99}, {40, 30, 1191}})
        for (int first = 0; first < w * h; ++first)
        {
            checkBoard(board, w, h, mines, first, seeds());
            ++tested;
        }
    std::printf("%d boards OK\n", tested);
    checkDistribution(board, seeds);
}
