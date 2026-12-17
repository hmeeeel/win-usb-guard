#pragma once
#ifndef I_TRAY_VIEW_H
#define I_TRAY_VIEW_H

#include <string>
#include <windows.h>

class ITrayViewListener {
public:
    virtual ~ITrayViewListener() = default;
    virtual void OnRestoreFromTray() = 0;
    virtual void OnTrayDoubleClick() = 0;
    virtual void OnTrayRightClick() = 0;
};

class ITrayView {
public:
    virtual ~ITrayView() = default;

    virtual void SetListener(ITrayViewListener* listener) = 0;
    virtual bool Create(HWND hParentWnd, HINSTANCE hInstance) = 0;
    virtual void Remove() = 0;
    virtual bool IsCreated() const = 0;
    virtual void ShowNotification(const std::wstring& title, const std::wstring& text, unsigned int timeout = 1000) = 0;
    virtual void SetTooltip(const std::wstring& tip) = 0;
    virtual void ShowContextMenu(HWND hWnd) = 0;
};

#endif // I_TRAY_VIEW_H