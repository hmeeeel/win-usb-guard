#pragma once
#ifndef I_DEVICE_MODEL_OBSERVER_H
#define I_DEVICE_MODEL_OBSERVER_H

#include "USBDeviceInfo.h"

class IDeviceModelObserver {
public:
    virtual ~IDeviceModelObserver() = default;

    virtual void OnDevicesUpdated() = 0;
    virtual void OnDeviceAdded(const USB::USBDeviceInfo& device) = 0;
    virtual void OnDeviceRemoved(const USB::USBDeviceInfo& device) = 0;
    virtual void OnDeviceStateChanged(const USB::USBDeviceInfo& device) = 0;
};

#endif // I_DEVICE_MODEL_OBSERVER_H