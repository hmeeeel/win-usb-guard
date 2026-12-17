#include <windows.h>
#include <commctrl.h>
#include <memory>
#include "ApplicationController.h"
#include "MainDialogView.h"
#include "TrayIconView.h"
#include "WindowsUSBService.h"
#include "FileLogger.h"
#include "ArduinoAuthService.h"
#include "DeviceBlocker.h"

#pragma comment(lib, "comctl32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' \
    name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
    processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

std::wstring GetLogFilePath() {
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);

    std::wstring path = exePath;
    path = path.substr(0, path.find_last_of(L"\\/"));
    path += L"\\usb_device_logs.txt";

    return path;
}

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
    INITCOMMONCONTROLSEX icc; //регистрация классов окон
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    std::wstring logFilePath = GetLogFilePath();
    auto mainView = std::make_unique<MainDialogView>(hInstance);
    auto trayView = std::make_unique<TrayIconView>();
    auto usbService = std::make_unique<WindowsUSBService>();
    auto logger = std::make_unique<USB::FileLogger>(logFilePath);
    auto authService = std::make_unique<USB::ArduinoAuthService>(L"COM5");
    auto deviceBlocker = std::make_unique<USB::DeviceBlocker>();

    ApplicationController controller(
        std::move(mainView),
        std::move(trayView),
        std::move(usbService),
        std::move(logger),
        std::move(authService),
        std::move(deviceBlocker)
    );

    return controller.Run(nCmdShow);
}