#include "MainDialogView.h"
#include <windowsx.h>
#include "Resource.h"

#pragma comment(lib, "comctl32.lib")

MainDialogView::MainDialogView(HINSTANCE hInstance)
    : m_hInstance(hInstance)
    , m_hWnd(nullptr)
    , m_hIcon(nullptr)
    , m_hIconSmall(nullptr)
    , m_hListBox(nullptr)
    , m_hInfoEdit(nullptr)
    , m_hChangeStateBtn(nullptr)
    , m_pListener(nullptr)
{
}

MainDialogView::~MainDialogView() {
    if (m_hIcon) DestroyIcon(m_hIcon);
    if (m_hIconSmall) DestroyIcon(m_hIconSmall); 
}

void MainDialogView::SetListener(IMainViewListener* listener) {
    m_pListener = listener;
}

int MainDialogView::Run(int nCmdShow) {
    INT_PTR result = DialogBoxParamW(
        m_hInstance,
        MAKEINTRESOURCEW(IDD_MAIN_DIALOG),
        nullptr,
        DialogProc,
        reinterpret_cast<LPARAM>(this)
    );

    return static_cast<int>(result);
}

void MainDialogView::Show() {
    ShowWindow(m_hWnd, SW_SHOW);
    ShowWindow(m_hWnd, SW_RESTORE);
    SetForegroundWindow(m_hWnd);
    SetActiveWindow(m_hWnd);
}

void MainDialogView::Hide() {
    ShowWindow(m_hWnd, SW_MINIMIZE);
    ShowWindow(m_hWnd, SW_HIDE);
}

void MainDialogView::Close() {
    m_trayIcon.Remove();
    EndDialog(m_hWnd, 0);
}

void MainDialogView::SetDeviceList(const std::vector<std::wstring>& devices) {
    SendMessageW(m_hListBox, LB_RESETCONTENT, 0, 0);

    for (const auto& device : devices) {
        SendMessageW(m_hListBox, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(device.c_str()));
    }
}

void MainDialogView::SetDeviceInfo(const std::wstring& info) {
    SetWindowTextW(m_hInfoEdit, info.c_str());
}

void MainDialogView::SetChangeButtonText(const std::wstring& text) {
    SetWindowTextW(m_hChangeStateBtn, text.c_str());
}

void MainDialogView::ShowChangeButton(bool show) {
    ShowWindow(m_hChangeStateBtn, show ? SW_SHOW : SW_HIDE);
}

void MainDialogView::ClearSelection() {
    SetWindowTextW(m_hInfoEdit, L"");
    ShowWindow(m_hChangeStateBtn, SW_HIDE);
}

int MainDialogView::GetSelectedDeviceIndex() const {
    return static_cast<int>(SendMessageW(m_hListBox, LB_GETCURSEL, 0, 0));
}

void MainDialogView::ShowError(const std::wstring& title, const std::wstring& message) {
    MessageBoxW(m_hWnd, message.c_str(), title.c_str(), MB_ICONERROR);
}

void MainDialogView::ShowAboutDialog() {
    DialogBoxW(m_hInstance, MAKEINTRESOURCEW(IDD_ABOUT_DIALOG), m_hWnd,
        [](HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) -> INT_PTR {
            switch (message) {
            case WM_INITDIALOG:
                return TRUE;
            case WM_COMMAND:
                if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
                    EndDialog(hDlg, LOWORD(wParam));
                    return TRUE;
                }
                break;
            }
            return FALSE;
        });
}

void MainDialogView::ShowLogsDialog(const std::wstring& title, const std::wstring& logs) {
    struct LogsDialogData {
        const std::wstring* title;
        const std::wstring* logs;
    };

    LogsDialogData data{ &title, &logs };

    DialogBoxParamW(m_hInstance, MAKEINTRESOURCEW(IDD_LOGS_DIALOG), m_hWnd,
        [](HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) -> INT_PTR {
            static LogsDialogData* pData = nullptr;

            switch (message) {
            case WM_INITDIALOG:
            {
                pData = reinterpret_cast<LogsDialogData*>(lParam);

                // Устанавливаем заголовок
                SetWindowTextW(hDlg, pData->title->c_str());

                // Получаем хэндл edit control
                HWND hEdit = GetDlgItem(hDlg, IDC_LOGS_EDIT);

                // Устанавливаем моноширинный шрифт для лучшей читаемости
                HFONT hFont = CreateFontW(
                    -12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas"
                );
                SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

                // Устанавливаем текст логов
                SetWindowTextW(hEdit, pData->logs->c_str());

                // Прокручиваем в конец
                int len = GetWindowTextLengthW(hEdit);
                SendMessageW(hEdit, EM_SETSEL, len, len);
                SendMessageW(hEdit, EM_SCROLLCARET, 0, 0);

                return TRUE;
            }
            case WM_COMMAND:
                if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
                    HWND hEdit = GetDlgItem(hDlg, IDC_LOGS_EDIT);
                    HFONT hFont = (HFONT)SendMessageW(hEdit, WM_GETFONT, 0, 0);
                    if (hFont) DeleteObject(hFont);

                    EndDialog(hDlg, LOWORD(wParam));
                    return TRUE;
                }
                break;
            case WM_SIZE:
            {
                RECT rc;
                GetClientRect(hDlg, &rc);

                HWND hEdit = GetDlgItem(hDlg, IDC_LOGS_EDIT);
                HWND hButton = GetDlgItem(hDlg, IDOK);

                RECT rcButton;
                GetWindowRect(hButton, &rcButton);
                int buttonHeight = rcButton.bottom - rcButton.top;
                int buttonWidth = rcButton.right - rcButton.left;

                SetWindowPos(hEdit, nullptr, 7, 7, rc.right - 14, rc.bottom - buttonHeight - 21, SWP_NOZORDER);
                SetWindowPos(hButton, nullptr,
                    rc.right - buttonWidth - 7,
                    rc.bottom - buttonHeight - 7,
                    0, 0, SWP_NOSIZE | SWP_NOZORDER);

                return TRUE;
            }
            }
            return FALSE;
        }, reinterpret_cast<LPARAM>(&data));
}

INT_PTR CALLBACK MainDialogView::DialogProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    MainDialogView* pThis = nullptr;

    if (message == WM_INITDIALOG) {
        pThis = reinterpret_cast<MainDialogView*>(lParam);
        pThis->m_hWnd = hWnd;
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
    }
    else pThis = reinterpret_cast<MainDialogView*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    if (pThis) return pThis->HandleMessage(message, wParam, lParam);

    return FALSE;
}

INT_PTR MainDialogView::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_INITDIALOG:
        return OnInitDialog();

    case WM_COMMAND:
        OnCommand(wParam, lParam);
        return TRUE;

    case WM_SYSCOMMAND:
        OnSysCommand(wParam, lParam);
        return TRUE;

    case WM_DEVICECHANGE:
        if (m_pListener) m_pListener->OnDeviceChangeEvent();
        return TRUE;

    case WM_TRAYICON:
        m_trayIcon.HandleTrayMessage(wParam, lParam);
        return TRUE;

    case WM_PAINT:
        OnPaint();
        return TRUE;

    case WM_CLOSE:
        if (m_pListener) m_pListener->OnExitRequested();
        return TRUE;

    case WM_DESTROY:
        m_trayIcon.Remove();
        PostQuitMessage(0);
        return TRUE;
    }

    return FALSE;
}

BOOL MainDialogView::OnInitDialog() {
    m_hIcon = LoadIconW(m_hInstance, MAKEINTRESOURCEW(IDI_MAIN_ICON));
    m_hIconSmall = (HICON)LoadImageW(m_hInstance, MAKEINTRESOURCEW(IDI_MAIN_ICON),
        IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);

    SendMessageW(m_hWnd, WM_SETICON, ICON_BIG, (LPARAM)m_hIcon);
    SendMessageW(m_hWnd, WM_SETICON, ICON_SMALL, (LPARAM)m_hIconSmall);

    m_hListBox = GetDlgItem(m_hWnd, IDC_DEVICE_LIST);
    m_hInfoEdit = GetDlgItem(m_hWnd, IDC_INFO_EDIT);
    m_hChangeStateBtn = GetDlgItem(m_hWnd, IDC_CHANGE_STATE_BTN); 

    ShowWindow(m_hChangeStateBtn, SW_HIDE);

    HMENU hSysMenu = GetSystemMenu(m_hWnd, FALSE);
    if (hSysMenu) {
        AppendMenuW(hSysMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hSysMenu, MF_STRING, IDM_ABOUTBOX, L"USB Viewer...");
    }

    if (m_pListener) m_pListener->OnViewInitialized();

    return TRUE;
}

void MainDialogView::OnCommand(WPARAM wParam, LPARAM lParam) {
    int wmId = LOWORD(wParam);
    int wmEvent = HIWORD(wParam);

    switch (wmId) {
    case IDOK:
    case IDCANCEL:
        if (m_pListener) {
            m_pListener->OnExitRequested();
        }
        break;

    case IDC_DEVICE_LIST:
        if (wmEvent == LBN_SELCHANGE && m_pListener) {
            m_pListener->OnDeviceSelected(GetSelectedDeviceIndex());
        }
        break;

    case IDC_CHANGE_STATE_BTN:
        if (m_pListener) {
            m_pListener->OnChangeStateRequested();
        }
        break;

    case IDC_SHOW_LOGS_BTN:
        if (m_pListener) {
            m_pListener->OnShowLogsRequested();
        }
        break;

    case IDC_SHOW_DEVICE_LOGS_BTN:
        if (m_pListener) {
            m_pListener->OnShowDeviceLogsRequested();
        }
        break;

    case IDM_SHOW:
        if (m_pListener) {
            m_pListener->OnRestoreFromTray();
        }
        break;

    case IDM_UPDATE:
        if (m_pListener) {
            m_pListener->OnRefreshRequested();
        }
        break;

    case IDM_SHOW_LOGS:
        if (m_pListener) {
            m_pListener->OnShowLogsRequested();
        }
        break;

    case IDM_ABOUT:
        if (m_pListener) {
            m_pListener->OnShowAboutRequested();
        }
        break;

    case IDM_EXIT:
        if (m_pListener) {
            m_pListener->OnExitRequested();
        }
        break;

    case IDC_SHOW_STATISTICS_BTN:
        if (m_pListener) {
            m_pListener->OnShowStatisticsRequested();
        }
        break;

    }
}

void MainDialogView::OnSysCommand(WPARAM wParam, LPARAM lParam) {
    UINT nID = (UINT)(wParam & 0xFFF0);

    switch (nID) {
    case SC_MINIMIZE:
        if (m_trayIcon.IsCreated() && m_pListener) {
            m_pListener->OnMinimizeToTray();
            return;
        }
        break;

    case IDM_ABOUTBOX:
        if (m_pListener) {
            m_pListener->OnShowAboutRequested();
        }
        return;
    }

    DefWindowProcW(m_hWnd, WM_SYSCOMMAND, wParam, lParam);
}

void MainDialogView::OnPaint() {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(m_hWnd, &ps);

    if (IsIconic(m_hWnd)) {
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);

        RECT rect;
        GetClientRect(m_hWnd, &rect);

        int x = (rect.right - rect.left - cxIcon) / 2;
        int y = (rect.bottom - rect.top - cyIcon) / 2;

        DrawIcon(hdc, x, y, m_hIcon);
    }

    EndPaint(m_hWnd, &ps);
}