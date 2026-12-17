#pragma once
#ifndef USB_DEVICE_MODEL_H
#define USB_DEVICE_MODEL_H

#include "USBDeviceInfo.h"
#include "IDeviceModelObserver.h"
#include <vector>
#include <algorithm>

class USBDeviceModel {
public:
    USBDeviceModel() = default;
    ~USBDeviceModel() = default;

    // Управление наблюдателями
    void AddObserver(IDeviceModelObserver* observer);
    void RemoveObserver(IDeviceModelObserver* observer);

    // Доступ к данным (только чтение)
    const USB::DeviceInfoSet& GetDevices() const { return m_devices; }
    const USB::USBDeviceInfo* GetDevice(size_t index) const;
    size_t GetDeviceCount() const { return m_devices.size(); }

    // Доступ к данным для модификации (для сервиса)
    USB::DeviceInfoSet& GetDevicesForUpdate() { return m_devices; }
    USB::USBDeviceInfo* GetDeviceForUpdate(size_t index);

    // Операции с данными
    void Clear();
    void RemoveDeviceAt(size_t index);
    void MarkAllUnchecked();

    // Уведомление наблюдателей
    void NotifyDevicesUpdated();
    void NotifyDeviceAdded(const USB::USBDeviceInfo& device);
    void NotifyDeviceRemoved(const USB::USBDeviceInfo& device);
    void NotifyDeviceStateChanged(const USB::USBDeviceInfo& device);

private:
    USB::DeviceInfoSet m_devices;
    std::vector<IDeviceModelObserver*> m_observers;
};

#endif // USB_DEVICE_MODEL_H