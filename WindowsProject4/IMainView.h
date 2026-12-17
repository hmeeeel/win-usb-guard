#pragma once
#ifndef I_MAIN_VIEW_H
#define I_MAIN_VIEW_H

#include <string>
#include <vector>
#include <windows.h>

class IMainViewListener {
public:
    virtual ~IMainViewListener() = default;

    virtual void OnViewInitialized() = 0;
    virtual void OnDeviceSelected(int index) = 0;
    virtual void OnChangeStateRequested() = 0;
    virtual void OnRefreshRequested() = 0;
    virtual void OnShowAboutRequested() = 0;
    virtual void OnExitRequested() = 0;
    virtual void OnMinimizeToTray() = 0;
    virtual void OnRestoreFromTray() = 0;
    virtual void OnDeviceChangeEvent() = 0;

    // логи
    virtual void OnShowLogsRequested() = 0;
    virtual void OnShowDeviceLogsRequested() = 0;
    virtual void OnShowStatisticsRequested() = 0;
};

class IMainView {
public:
    virtual ~IMainView() = default;

    virtual void SetListener(IMainViewListener* listener) = 0;
    
    // Управление окном
    virtual int Run(int nCmdShow) = 0;
    virtual void Show() = 0;
    virtual void Hide() = 0;
    virtual void Close() = 0;
    virtual HWND GetHandle() const = 0;
    virtual HINSTANCE GetInstance() const = 0;

    // Обновление UI
    virtual void SetDeviceList(const std::vector<std::wstring>& devices) = 0;
    virtual void SetDeviceInfo(const std::wstring& info) = 0;
    virtual void SetChangeButtonText(const std::wstring& text) = 0;
    virtual void ShowChangeButton(bool show) = 0;
    virtual void ClearSelection() = 0;

    // Диалоги
    virtual void ShowError(const std::wstring& title, const std::wstring& message) = 0;
    virtual void ShowAboutDialog() = 0;

    // Получение состояния
    virtual int GetSelectedDeviceIndex() const = 0;
    virtual void ShowLogsDialog(const std::wstring& title, const std::wstring& logs) = 0;
};

#endif // I_MAIN_VIEW_H