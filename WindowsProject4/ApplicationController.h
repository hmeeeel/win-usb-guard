#pragma once

#include "IMainView.h"
#include "ITrayView.h"
#include "IDeviceModelObserver.h"
#include "USBDeviceInfo.h"
#include "IArduinoAuthService.h"
#include "IDeviceBlocker.h"
#include "ILogger.h"
#include "DeviceStatistics.h"
#include "StatisticsDialog.h"
#include <memory>
#include <string>
#include <set>
#include <map>
#include <mutex>
#include "USBDeviceModel.h"

class IMainView;
class ITrayView;
class IUSBDeviceService;

class ApplicationController : public IMainViewListener, public ITrayViewListener, public IDeviceModelObserver
{
public:
    ApplicationController(
        std::unique_ptr<IMainView> view,
        std::unique_ptr<ITrayView> trayView,
        std::unique_ptr<IUSBDeviceService> service,
        std::unique_ptr<USB::ILogger> logger,
        std::unique_ptr<USB::IArduinoAuthService> authService,
        std::unique_ptr<USB::IDeviceBlocker> deviceBlocker);

    ~ApplicationController();

    int Run(int nCmdShow);
    // IMainViewListener
    void OnViewInitialized() override;
    void OnDeviceSelected(int index) override;
    void OnChangeStateRequested() override;
    void OnRefreshRequested() override;
    void OnShowAboutRequested() override;
    void OnExitRequested() override;
    void OnMinimizeToTray() override;
    void OnShowLogsRequested() override;
    void OnShowDeviceLogsRequested() override;
    void OnUnblockDeviceRequested();
    // ITrayViewListener
    void OnTrayDoubleClick() override;
    void OnTrayRightClick() override;
    void OnRestoreFromTray() override;
    // IDeviceModelObserver
    void OnDevicesUpdated() override;
    void OnDeviceAdded(const USB::USBDeviceInfo& device) override;
    void OnDeviceRemoved(const USB::USBDeviceInfo& device) override;
    void OnDeviceStateChanged(const USB::USBDeviceInfo& device) override;
    void OnDeviceChangeEvent();

private:
    void LoadDevices(bool silent = false);
    void UpdateView();
    void UpdateDeviceInfo(int index);
    std::wstring FormatDeviceInfo(const USB::USBDeviceInfo& device);
    void SendNotification(const std::wstring& title, const std::wstring& text, unsigned int timeout);
    void HandleError();
    //АУТЕНТИФИКАЦИЯ
    void OnShowStatisticsRequested();
    bool IsArduinoDevice(const USB::USBDeviceInfo& device) const;
    bool IsDevicePendingAuth(const std::wstring& instanceId) const;
    void HandleNewDevice(USB::USBDeviceInfo& device);
    void OnAuthenticationComplete(const std::wstring& deviceInstanceId, USB::AuthResult result);
    std::wstring GetDeviceKey(const USB::USBDeviceInfo& device) const;
    bool IsDeviceBlocked(const USB::USBDeviceInfo& device) const;
    bool IsDeviceBlocked(const std::wstring& instanceId) const;
    void AddToBlockedList(const USB::USBDeviceInfo& device);
    void AddToBlockedList(const std::wstring& instanceId);
    void RemoveFromBlockedList(const USB::USBDeviceInfo& device);
    void RemoveFromBlockedList(const std::wstring& instanceId);
    bool TryUnblockDevice(USB::USBDeviceInfo& device);
    //НЕМЕДЛЕННАЯ БЛОКИРОВКА
    bool BlockDeviceImmediately(USB::USBDeviceInfo& device);
    bool UnblockDeviceAfterAuth(const std::wstring& instanceId);

private:
    std::unique_ptr<USB::DeviceStatistics> m_statistics;
    std::unique_ptr<StatisticsDialog> m_statisticsDialog;
    std::unique_ptr<IMainView> m_view;
    std::unique_ptr<ITrayView> m_trayView;
    std::unique_ptr<IUSBDeviceService> m_service;
    std::unique_ptr<USB::ILogger> m_logger;
    std::unique_ptr<USB::IArduinoAuthService> m_authService;
    std::unique_ptr<USB::IDeviceBlocker> m_deviceBlocker;
    USBDeviceModel m_model;
    unsigned int m_notificationTimeout;
    bool m_authEnabled;
    std::wstring m_arduinoVid;
    std::wstring m_arduinoPid;
    mutable std::mutex m_authMutex;
    std::set<std::wstring> m_pendingAuthDevices;
    std::set<std::wstring> m_blockedDevices;
    std::map<std::wstring, USB::USBDeviceInfo> m_blockedDeviceInfo;
    std::set<std::wstring> m_manuallyBlockedDevices;
};

