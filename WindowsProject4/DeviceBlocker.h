// DeviceBlocker.h
#pragma once

#include "IDeviceBlocker.h"
#include <Windows.h>
#include <SetupAPI.h>
#include <cfgmgr32.h>

namespace USB {

    class DeviceBlocker : public IDeviceBlocker {
    public:
        DeviceBlocker() = default;
        ~DeviceBlocker() override = default;

        BlockResult BlockDevice(const USBDeviceInfo& device) override;
        BlockResult UnblockDevice(const USBDeviceInfo& device) override;
        bool IsBlocked(const USBDeviceInfo& device) const override;

    private:
        BlockResult ChangeDeviceState(const USBDeviceInfo& device, bool enable);
        HDEVINFO GetDeviceInfoSet() const;
    };

} // namespace USB