#pragma once
#ifndef I_USB_DEVICE_SERVICE_H
#define I_USB_DEVICE_SERVICE_H

#include "USBDeviceInfo.h" 
class IUSBDeviceService {
public:
    virtual ~IUSBDeviceService() = default;

    // Обновить список устройств
    virtual bool UpdateDevices(USB::DeviceInfoSet& devices) = 0;

    // Изменить состояние устройства
    virtual USB::ChangeStateResult ChangeDeviceState(USB::USBDeviceInfo& device, USB::DeviceState newState) = 0;

    // Освободить ресурсы
    virtual void Release() = 0;
};

#endif // I_USB_DEVICE_SERVICE_H