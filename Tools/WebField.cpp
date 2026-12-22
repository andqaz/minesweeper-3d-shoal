// Экспорт общей модели для WebAssembly. Закрытые клетки не раскрывают мины до проигрыша.
#include "../Source/Shoal/PierPick.h"
#include "../Source/Shoal/Lesson.h"
static Shoal::Field board;
extern "C"
{
    /// Индекс начала самостоятельной задачи без подсказки ответа.
    int lessonPractice()
    {
        return Shoal::Practice;
    }
    /// Переключает учебное поле перед первой клеткой каждого примера.
    int lessonBegin(int step)
    {
        return Shoal::beginExample(step, board);
    }
    /// Число ходов до итоговой карточки.
    int lessonMoves()
    {
        return Shoal::LessonMoves;
    }
    /// Возвращает указатель на строку UTF-8 для карточки или сообщения об ошибке.
    const char *lessonText(int step, int line, int index, int mark)
    {
        if (step < 0 || step > Shoal::LessonMoves)
            return "";
        const auto &s = Shoal::Lesson[step];
        if (line == 0)
            return s.title;
        if (line == 1)
            return s.reason;
        if (line == 2)
            return s.instruction;
        return Shoal::lessonError(step, index, mark != 0, board);
    }
    /// Указывает тип обводки учебной клетки.
    int lessonRole(int step, int index, int hint)
    {
        if (step < 0 || step >= Shoal::LessonMoves || index < 0 || index >= 25)
            return 0;
        return Shoal::lessonRole(step, index, board, hint != 0);
    }
    /// Возвращает индекс груза под указателем или -1 для клика по настилу.
    int pickCargo(double x, double y, double dx, double dy)
    {
        return Shoal::pickCargo(board, x, y, dx, dy);
    }
    /// Запускает партию по параметрам формы и начальному состоянию генератора.
    int reset(int w, int h, int mines, unsigned seed)
    {
        return board.reset(w, h, mines, seed);
    }
    /// Открывает клетку или меняет флаг. Единица означает изменение поля.
    int play(int i, int mark)
    {
        return board.play(i, mark != 0);
    }
    /// Возвращает число, -1 для крышки, -2 для флага или -3 для мины.
    int cell(int i)
    {
        if (i < 0 || i >= board.width * board.height)
            return -1;
        auto &c = board.cells[i];
        return c.flag ? -2 : board.result < 0 && c.mine ? -3 : c.open ? c.count : -1;
    }
    /// Задержка подрыва в миллисекундах. Для клеток вне цепочки возвращает -1.
    int ignition(int i)
    {
        return board.result < 0 && i >= 0 && i < board.width * board.height && board.cells[i].mine
                   ? board.cells[i].ignitionMs
                   : -1;
    }
    /// Не раскрывает правильность флага до конца игры.
    int found(int i)
    {
        return i >= 0 && i < board.width * board.height && board.found(i);
    }
    /// Возвращает исход партии.
    int result()
    {
        return board.result;
    }
    /// Индекс взорванной мины либо -1.
    int hit()
    {
        return board.hit;
    }
    /// Сообщает интерфейсу причину отказа, не раскрывая содержимое клетки.
    int flagLimit(int index)
    {
        return board.flagLimit(index);
    }
    /// Возвращает задержку окна итогов в миллисекундах.
    int resultDelay()
    {
        return board.resultDelay();
    }
    /// Счётчик оставшихся флагов.
    int left()
    {
        return board.mines - board.flags;
    }
}
