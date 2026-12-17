#pragma once
#ifndef TRAY_ICON_VIEW_H
#define TRAY_ICON_VIEW_H
#include "ITrayView.h"
#include "resource.h"    
#include <shellapi.h>

class TrayIconView : public ITrayView {
public:
    TrayIconView();
    ~TrayIconView() override;

    void SetListener(ITrayViewListener* listener) override;

    bool Create(HWND hParentWnd, HINSTANCE hInstance) override;
    void Remove() override;
    bool IsCreated() const override { return m_bCreated; }

    void ShowNotification(const std::wstring& title, const std::wstring& text, unsigned int timeout = 1000) override;
    void SetTooltip(const std::wstring& tip) override;
    void ShowContextMenu(HWND hWnd) override;

    void HandleTrayMessage(WPARAM wParam, LPARAM lParam);

private:
    NOTIFYICONDATAW m_nid;
    bool m_bCreated;
    ITrayViewListener* m_pListener;
    HINSTANCE m_hInstance;
};

#endif // TRAY_ICON_VIEW_H