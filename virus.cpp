#include <windows.h>
#include <vector>
#include <string>
#include <ctime>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// Глобальные переменные
int screenW, screenH;
std::vector<std::wstring> consoleLines;
int bgMode = 0; // Режим "смены обоев"
DWORD startTime;

// Список фейковых команд для вывода на экран
const wchar_t* fakeCommands[] = {
    L"C:\\Windows\\System32> netsh advfirewall set allprofiles state off",
    L"[OK] Firewall disabled.",
    L"C:\\Windows\\System32> taskkill /f /im explorer.exe",
    L"SUCCESS: The process \"explorer.exe\" has been terminated.",
    L"Downloading payload from 192.168.0.104:4444...",
    L"[##########..........] 52% - trojan_gdi.dll",
    L"[####################] 100% - Complete.",
    L"Injecting GDI hooks into desktop window manager...",
    L"WARNING: Critical system registry hive modified!",
    L"Overwriting wallpaper buffer...",
    L"ERROR 0x0000007B: INACCESSIBLE_BOOT_DEVICE",
    L"Formatting drive C:\\ ... [SIMULATION MODE]",
    L"Press ESC or F12 to exit safely."
};
const int numCommands = sizeof(fakeCommands) / sizeof(fakeCommands[0]);

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        // Таймер 1: быстрый для GDI-эффектов (каждые 40 мс)
        SetTimer(hwnd, 1, 40, NULL);
        // Таймер 2: добавление текста и "смена обоев" (каждые 400 мс)
        SetTimer(hwnd, 2, 400, NULL);
        startTime = GetTickCount();
        break;

    case WM_TIMER:
        if (wParam == 1) {
            InvalidateRect(hwnd, NULL, FALSE);
        }
        else if (wParam == 2) {
            // Добавляем случайную команду в лог
            int idx = rand() % numCommands;
            consoleLines.push_back(fakeCommands[idx]);
            if (consoleLines.size() > 28) {
                consoleLines.erase(consoleLines.begin());
            }

            // Каждые несколько секунд меняем цвет "обоев"
            if (rand() % 5 == 0) {
                bgMode = (bgMode + 1) % 4;
            }
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // 1. Имитация смены обоев (заливка фона разными цветами/паттернами)
        COLORREF bgColors[] = { RGB(10, 10, 10), RGB(120, 0, 0), RGB(0, 0, 130), RGB(20, 20, 20) };
        HBRUSH hBrush = CreateSolidBrush(bgColors[bgMode]);
        RECT rc = { 0, 0, screenW, screenH };
        FillRect(hdc, &rc, hBrush);
        DeleteObject(hBrush);

        // 2. Отрисовка "хакерских" команд на экране
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(0, 255, 70)); // Ярко-зеленый текст
        HFONT hFont = CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
        HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

        int y = 30;
        for (size_t i = 0; i < consoleLines.size(); ++i) {
            TextOutW(hdc, 40, y, consoleLines[i].c_str(), consoleLines[i].length());
            y += 26;
        }
        SelectObject(hdc, hOldFont);
        DeleteObject(hFont);

        // 3. GDI-эффекты поверх нарисованного
        // Эффект 1: Смещение случайной горизонтальной полосы (глитч)
        int sliceY = rand() % screenH;
        int sliceH = 10 + (rand() % 60);
        int shiftX = (rand() % 60) - 30;
        BitBlt(hdc, shiftX, sliceY, screenW, sliceH, hdc, 0, sliceY, SRCCOPY);

        // Эффект 2: Периодическая инверсия цветов всего экрана
        if ((GetTickCount() - startTime) % 3000 < 250) {
            PatBlt(hdc, 0, 0, screenW, screenH, DSTINVERT);
        }

        // Эффект 3: Легкое сжатие внутрь (эффект туннеля)
        StretchBlt(hdc, 5, 5, screenW - 10, screenH - 10, hdc, 0, 0, screenW, screenH, SRCCOPY);

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_KEYDOWN:
        // Аварийный выход по ESC или F12
        if (wParam == VK_ESCAPE || wParam == VK_F12) {
            DestroyWindow(hwnd);
        }
        break;

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        KillTimer(hwnd, 2);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    srand((unsigned int)time(NULL));
    screenW = GetSystemMetrics(SM_CXSCREEN);
    screenH = GetSystemMetrics(SM_CYSCREEN);

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"GdiPrankSim";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    // Создаем окно поверх всех окон без рамок
    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST,
        L"GdiPrankSim",
        L"System Alert",
        WS_POPUP | WS_VISIBLE,
        0, 0, screenW, screenH,
        NULL, NULL, hInstance, NULL
    );

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
