// DeviceBlocker.cpp
#include "DeviceBlocker.h"

#pragma comment(lib, "setupapi.lib")

namespace USB {

    HDEVINFO DeviceBlocker::GetDeviceInfoSet() const {
        return SetupDiGetClassDevs(
            NULL,
            L"USB",
            NULL,
            DIGCF_ALLCLASSES | DIGCF_PRESENT
        );
    }

    BlockResult DeviceBlocker::ChangeDeviceState(const USBDeviceInfo& device, bool enable) {
        HDEVINFO hDevInfo = SetupDiGetClassDevs(
            NULL,
            device.InstanceID.c_str(),
            NULL,
            DIGCF_DEVICEINTERFACE | DIGCF_ALLCLASSES
        );

        if (hDevInfo == INVALID_HANDLE_VALUE) {
            // Попробуем другой способ
            hDevInfo = GetDeviceInfoSet();
            if (hDevInfo == INVALID_HANDLE_VALUE) {
                return BlockResult::ERROR_UNKNOWN;
            }
        }

        SP_DEVINFO_DATA devInfoData;
        devInfoData.cbSize = sizeof(SP_DEVINFO_DATA);

        bool found = false;
        for (DWORD i = 0; SetupDiEnumDeviceInfo(hDevInfo, i, &devInfoData); i++) {
            wchar_t instanceId[MAX_DEVICE_ID_LEN];
            if (CM_Get_Device_IDW(devInfoData.DevInst, instanceId, MAX_DEVICE_ID_LEN, 0) == CR_SUCCESS) {
                if (_wcsicmp(instanceId, device.InstanceID.c_str()) == 0) {
                    found = true;
                    break;
                }
            }
        }

        if (!found) {
            SetupDiDestroyDeviceInfoList(hDevInfo);
            return BlockResult::DEVICE_NOT_FOUND;
        }

        SP_PROPCHANGE_PARAMS propChangeParams;
        propChangeParams.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
        propChangeParams.ClassInstallHeader.InstallFunction = DIF_PROPERTYCHANGE;
        propChangeParams.StateChange = enable ? DICS_ENABLE : DICS_DISABLE;
        propChangeParams.Scope = DICS_FLAG_CONFIGSPECIFIC;
        propChangeParams.HwProfile = 0;

        if (!SetupDiSetClassInstallParamsW(
            hDevInfo,
            &devInfoData,
            &propChangeParams.ClassInstallHeader,
            sizeof(propChangeParams))) {
            DWORD error = GetLastError();
            SetupDiDestroyDeviceInfoList(hDevInfo);

            if (error == ERROR_ACCESS_DENIED) {
                return BlockResult::ACCESS_DENIED;
            }
            return BlockResult::ERROR_UNKNOWN;
        }

        if (!SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, hDevInfo, &devInfoData)) {
            DWORD error = GetLastError();
            SetupDiDestroyDeviceInfoList(hDevInfo);

            if (error == ERROR_ACCESS_DENIED) {
                return BlockResult::ACCESS_DENIED;
            }
            if (error == ERROR_NOT_DISABLEABLE) {
                return BlockResult::NOT_DISABLEABLE;
            }
            return BlockResult::ERROR_UNKNOWN;
        }

        SetupDiDestroyDeviceInfoList(hDevInfo);
        return BlockResult::SUCCESS;
    }

    BlockResult DeviceBlocker::BlockDevice(const USBDeviceInfo& device) {
        if (device.DevState == DeviceState::DISABLED) {
            return BlockResult::ALREADY_BLOCKED;
        }
        return ChangeDeviceState(device, false);
    }

    BlockResult DeviceBlocker::UnblockDevice(const USBDeviceInfo& device) {
        return ChangeDeviceState(device, true);
    }

    bool DeviceBlocker::IsBlocked(const USBDeviceInfo& device) const {
        return device.DevState == DeviceState::DISABLED;
    }

} // namespace USB