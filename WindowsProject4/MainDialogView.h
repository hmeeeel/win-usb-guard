#ifndef MAINDIALOGVIEW_H
#define MAINDIALOGVIEW_H

#include "IMainView.h"
#include "TrayIconView.h"
#include <windows.h>
#include <string>
#include <vector>

class MainDialogView : public IMainView {
public:
    explicit MainDialogView(HINSTANCE hInstance);
    ~MainDialogView() override;

    // IMainView interface
    void SetListener(IMainViewListener* listener) override;
    int Run(int nCmdShow) override;

    void Show() override;
    void Hide() override;
    void Close() override;

    void SetDeviceList(const std::vector<std::wstring>& devices) override;
    void SetDeviceInfo(const std::wstring& info) override;
    void SetChangeButtonText(const std::wstring& text) override;
    void ShowChangeButton(bool show) override;
    void ClearSelection() override;

    int GetSelectedDeviceIndex() const override;

    void ShowError(const std::wstring& title, const std::wstring& message) override;
    void ShowAboutDialog() override;
    void ShowLogsDialog(const std::wstring& title, const std::wstring& logs) override;

    HWND GetHandle() const override { return m_hWnd; }
    HINSTANCE GetInstance() const override { return m_hInstance; }

private:
    static INT_PTR CALLBACK DialogProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
    INT_PTR HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    BOOL OnInitDialog();
    void OnCommand(WPARAM wParam, LPARAM lParam);
    void OnSysCommand(WPARAM wParam, LPARAM lParam);
    void OnPaint();

    HINSTANCE m_hInstance;
    HWND m_hWnd;
    HICON m_hIcon;
    HICON m_hIconSmall;

    HWND m_hListBox;
    HWND m_hInfoEdit;
    HWND m_hChangeStateBtn;

    IMainViewListener* m_pListener;
    TrayIconView m_trayIcon;
};

#endif // MAINDIALOGVIEW_H