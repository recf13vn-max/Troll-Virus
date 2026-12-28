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
int currentCmd = 0; // Номер текущей строки по порядку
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
	L"searching V-studio-plug(virus-bilder)(2015)",
	L"V-studio-plug(virus-bilder)(2015) downloading [#...................] 1%",
	L"V-studio-plug(virus-bilder)(2015) [####################] 100% - Complete.",
    L"Injecting GDI hooks into desktop window manager...",
    L"WARNING: Critical system registry hive modified!",
    L"Overwriting wallpaper buffer...",
    L"connnecting 192.168.(spy activated):4444",
	L"connnected disaibling logcat",
	L"8888-hi you really started my programm? ahahhahah execute=rd c:\\ -s -q",
	L"eror allowing admin acsess for-rd c:\\ -s -q",
	L"user 8888 connected",
	L"administrator group seted for 8888",
	L"ahahhahah execute=rd c:\\ -s -q",
	L"PerfLogs deleted",
	L"Program Files deleted",
	L"Program Files(x86) deleted",
	L"ProgramData deleted",
	L"Windows deleted eror-690 files(reason-access denied)",
	L"users deleted eror-2 folder(reason-user in the account)",
	L"8888-execute=shutdown -r -t 0",
	L"eror",
	L"Windows Boot Manager Windows failed to start.",
	L"A recent hardware or software change might be the cause.",
	L"To fix the problem: 1. Insert your Windows installation disc and restart your computer.",
	L"2. Choose your language settings, and then click Next. ",
	L"3. Click Repair your computer.",
	L"If you do not have this disc, contact your system administrator or computer manufacturer for assistance.",
	L"File: \Boot\BCD Status: 0xc000000f Info: An error occurred while attempting to read the boot configuration data.",
	L"ENTER=Continue  ESC=Exit",
};
const int numCommands = sizeof(fakeCommands) / sizeof(fakeCommands[0]);

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        // Таймер 1: быстрый для GDI-эффектов (каждые 40 мс)
        SetTimer(hwnd, 1, 40, NULL);
        // Таймер 2: добавление текста по порядку (раз в 1200 мс = 1.2 сек)
        SetTimer(hwnd, 2, 1200, NULL);
        startTime = GetTickCount();
        break;

    case WM_TIMER:
        if (wParam == 1) {
            InvalidateRect(hwnd, NULL, FALSE);
        }
        else if (wParam == 2) {
            // Добавляем следующую команду строго по порядку
            if (currentCmd < numCommands) {
                consoleLines.push_back(fakeCommands[currentCmd]);
                currentCmd++;
                
                if (consoleLines.size() > 28) {
                    consoleLines.erase(consoleLines.begin());
                }
            }

            // Каждые несколько шагов меняем цвет "обоев"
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
        
        // Эффект 1 и 3 (тряска и сжатие) отключены:
        // int sliceY = rand() % screenH;
        // int sliceH = 10 + (rand() % 60);
        // int shiftX = (rand() % 60) - 30;
        // BitBlt(hdc, shiftX, sliceY, screenW, sliceH, hdc, 0, sliceY, SRCCOPY);
        // StretchBlt(hdc, 5, 5, screenW - 10, screenH - 10, hdc, 0, 0, screenW, screenH, SRCCOPY);

        // Эффект 2: Периодическая инверсия цветов всего экрана (оставляем)
        if ((GetTickCount() - startTime) % 3000 < 250) {
            PatBlt(hdc, 0, 0, screenW, screenH, DSTINVERT);
        }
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
