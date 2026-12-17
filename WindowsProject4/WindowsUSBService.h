#pragma once
#ifndef WINDOWS_USB_SERVICE_H
#define WINDOWS_USB_SERVICE_H

#include "IUSBDeviceService.h"
#include <windows.h>
#include <SetupAPI.h>
#include "USBDeviceInfo.h"

class WindowsUSBService : public IUSBDeviceService {
public:
    WindowsUSBService();
    ~WindowsUSBService() override;

    bool UpdateDevices(USB::DeviceInfoSet& devices) override;
    USB::ChangeStateResult ChangeDeviceState(USB::USBDeviceInfo& device, USB::DeviceState newState) override;
    void Release() override;

private:
    USB::DeviceState GetDeviceState(DWORD deviceInstance);
    void FillDetailInfo(USB::USBDeviceInfo& info,
        HDEVINFO hDevInfo,
        SP_DEVINFO_DATA& deviceInfoData,
        WCHAR* szDeviceInstanceID);

    // Сохранение/восстановление SP_DEVINFO_DATA в/из ServiceData
    void StoreDevInfoData(USB::USBDeviceInfo& info, const SP_DEVINFO_DATA& data);
    bool RestoreDevInfoData(const USB::USBDeviceInfo& info, SP_DEVINFO_DATA& data);

    HDEVINFO m_hDevInfo;
};

#endif // WINDOWS_USB_SERVICE_H