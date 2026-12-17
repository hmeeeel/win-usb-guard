#include "USBDeviceModel.h"

void USBDeviceModel::AddObserver(IDeviceModelObserver* observer) {
    if (observer) m_observers.push_back(observer);
}

void USBDeviceModel::RemoveObserver(IDeviceModelObserver* observer) {
    m_observers.erase(
        std::remove(m_observers.begin(), m_observers.end(), observer),
        m_observers.end()
    );
}

const USB::USBDeviceInfo* USBDeviceModel::GetDevice(size_t index) const {
    if (index < m_devices.size()) return &m_devices[index];
    return nullptr;
}

USB::USBDeviceInfo* USBDeviceModel::GetDeviceForUpdate(size_t index) {
    if (index < m_devices.size()) return &m_devices[index];
    return nullptr;
}

void USBDeviceModel::Clear() {
    m_devices.clear();
}

void USBDeviceModel::RemoveDeviceAt(size_t index) {
    if (index < m_devices.size()) {
        USB::USBDeviceInfo removed = std::move(m_devices[index]);
        m_devices.erase(m_devices.begin() + index);
        NotifyDeviceRemoved(removed);
    }
}

void USBDeviceModel::MarkAllUnchecked() {
    for (auto& device : m_devices) {
        device.EntState = USB::EntryState::UNCHECKED;
    }
}

void USBDeviceModel::NotifyDevicesUpdated() {
    for (auto* observer : m_observers) {
        observer->OnDevicesUpdated();
    }
}

void USBDeviceModel::NotifyDeviceAdded(const USB::USBDeviceInfo& device) {
    for (auto* observer : m_observers) {
        observer->OnDeviceAdded(device);
    }
}

void USBDeviceModel::NotifyDeviceRemoved(const USB::USBDeviceInfo& device) {
    for (auto* observer : m_observers) {
        observer->OnDeviceRemoved(device);
    }
}

void USBDeviceModel::NotifyDeviceStateChanged(const USB::USBDeviceInfo& device) {
    for (auto* observer : m_observers) {
        observer->OnDeviceStateChanged(device);
    }
}