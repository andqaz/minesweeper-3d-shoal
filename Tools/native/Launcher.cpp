/**
 * Загрузчик Windows ARM64 для автономного архива SHOAL.
 * Запускает расположенную рядом нативную игру Unreal с переданными параметрами.
 * Не зависит от эмуляции x64 и установленного Visual C++ Runtime.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

/// Запускает игру по абсолютному пути и передаёт вызывающей программе её код выхода.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int)
{
    std::wstring path(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length >= path.size())
        return 1;
    path.resize(length);
    const auto folder = path.substr(0, path.find_last_of(L'\\'));
    const auto game = folder + L"\\Shoal\\Binaries\\Win64\\Shoal-Win64-Shippingarm64.exe";
    auto command = L"\"" + game + L"\" " + arguments;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(game.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                        folder.c_str(), &startup, &process))
    {
        const auto error = GetLastError();
        const auto message = game + L"\nWindows error " + std::to_wstring(error);
        MessageBoxW(nullptr, message.c_str(), L"Minesweeper 3D: SHOAL", MB_OK | MB_ICONERROR);
        return static_cast<int>(error);
    }
    CloseHandle(process.hThread);
    DWORD result = 1;
    if (WaitForSingleObject(process.hProcess, INFINITE) == WAIT_OBJECT_0)
        GetExitCodeProcess(process.hProcess, &result);
    CloseHandle(process.hProcess);
    return static_cast<int>(result);
}
