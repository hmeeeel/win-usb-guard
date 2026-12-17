#include "TrayIconView.h"
#include <strsafe.h>
#include "resource.h" 
TrayIconView::TrayIconView()
    : m_bCreated(false)
    , m_pListener(nullptr)
    , m_hInstance(nullptr)
{
    ZeroMemory(&m_nid, sizeof(m_nid));
}

TrayIconView::~TrayIconView() {
    Remove();
}

void TrayIconView::SetListener(ITrayViewListener* listener) {
    m_pListener = listener;
}

bool TrayIconView::Create(HWND hParentWnd, HINSTANCE hInstance) {
    if (m_bCreated)
        return true;

    m_hInstance = hInstance;

    HICON hIcon = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_MAIN_ICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

    m_nid.cbSize = sizeof(NOTIFYICONDATAW);
    m_nid.hWnd = hParentWnd;
    m_nid.uID = ID_TRAY_ICON;
    m_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_nid.uCallbackMessage = WM_TRAYICON;
    m_nid.hIcon = hIcon;
    StringCchCopyW(m_nid.szTip, ARRAYSIZE(m_nid.szTip), L"USB Viewer running");

    m_bCreated = Shell_NotifyIconW(NIM_ADD, &m_nid) != FALSE;

    if (m_bCreated) {
        m_nid.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, &m_nid);
    }

    return m_bCreated;
}

void TrayIconView::Remove() {
    if (m_bCreated) {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        if (m_nid.hIcon) {
            DestroyIcon(m_nid.hIcon);
            m_nid.hIcon = nullptr;
        }
        m_bCreated = false;
    }
}

// показ
void TrayIconView::ShowNotification(const std::wstring& title,
    const std::wstring& text,
    unsigned int timeout) {
    if (!m_bCreated)
        return;

    m_nid.uFlags = NIF_INFO;
    StringCchCopyW(m_nid.szInfoTitle, ARRAYSIZE(m_nid.szInfoTitle), title.c_str());
    StringCchCopyW(m_nid.szInfo, ARRAYSIZE(m_nid.szInfo), text.c_str());
    m_nid.uTimeout = timeout;
    m_nid.dwInfoFlags = NIIF_INFO;

    Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

void TrayIconView::SetTooltip(const std::wstring& tip) {
    if (!m_bCreated)
        return;

    m_nid.uFlags = NIF_TIP;
    StringCchCopyW(m_nid.szTip, ARRAYSIZE(m_nid.szTip), tip.c_str());
    Shell_NotifyIconW(NIM_MODIFY, &m_nid);
}

void TrayIconView::ShowContextMenu(HWND hWnd) {
    HMENU hMenu = LoadMenuW(m_hInstance, MAKEINTRESOURCEW(IDR_TRAY_MENU));
    if (!hMenu)
        return;

    HMENU hPopup = GetSubMenu(hMenu, 0);
    if (!hPopup) {
        DestroyMenu(hMenu);
        return;
    }

    SetForegroundWindow(hWnd);

    POINT pt;
    GetCursorPos(&pt);
    TrackPopupMenu(hPopup, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);

    DestroyMenu(hMenu);
}

void TrayIconView::HandleTrayMessage(WPARAM wParam, LPARAM lParam) {
    if (!m_pListener)
        return;

    UINT uMsg = LOWORD(lParam);

    switch (uMsg) {
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
        m_pListener->OnTrayDoubleClick();
        break;

    case WM_RBUTTONUP:
        m_pListener->OnTrayRightClick();
        break;
    }
}