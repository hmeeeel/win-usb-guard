#include "WindowsUSBService.h"
#include <algorithm>
#include <cfgmgr32.h>
#include <devpkey.h>
#include <tchar.h>

#pragma comment(lib, "SetupAPI.lib")
#pragma comment(lib, "Cfgmgr32.lib")

#ifdef DEFINE_DEVPROPKEY
#undef DEFINE_DEVPROPKEY
#endif

#define DEFINE_DEVPROPKEY(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8, pid) \
    EXTERN_C const DEVPROPKEY DECLSPEC_SELECTANY name = { { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }, pid }

DEFINE_DEVPROPKEY(MY_DEVPKEY_Device_BusReportedDeviceDesc, 0x540b947e, 0x8b40, 0x45bc, 0xa8, 0xa2, 0x6a, 0x0b, 0x89, 0x4c, 0xbd, 0xa2, 4);
DEFINE_DEVPROPKEY(MY_DEVPKEY_Device_FriendlyName, 0xa45c254e, 0xdf1c, 0x4efd, 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0, 14);
DEFINE_DEVPROPKEY(MY_DEVPKEY_DeviceDisplay_Category, 0x78c34fc8, 0x104a, 0x4aca, 0x9e, 0xa4, 0x52, 0x4d, 0x52, 0x99, 0x6e, 0x57, 0x5a);
DEFINE_DEVPROPKEY(MY_DEVPKEY_Device_LocationInfo, 0xa45c254e, 0xdf1c, 0x4efd, 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0, 15);
DEFINE_DEVPROPKEY(MY_DEVPKEY_Device_Manufacturer, 0xa45c254e, 0xdf1c, 0x4efd, 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0, 13);

#define USB_ENUMERATOR L"USB"

WindowsUSBService::WindowsUSBService(): m_hDevInfo(INVALID_HANDLE_VALUE)
{
}

WindowsUSBService::~WindowsUSBService() {
    Release();
}

void WindowsUSBService::Release() {
    if (m_hDevInfo != INVALID_HANDLE_VALUE) {
        SetupDiDestroyDeviceInfoList(m_hDevInfo);
        m_hDevInfo = INVALID_HANDLE_VALUE;
    }
}

void WindowsUSBService::StoreDevInfoData(USB::USBDeviceInfo& info, const SP_DEVINFO_DATA& data) {
    info.ServiceData.resize(sizeof(SP_DEVINFO_DATA));
    memcpy(info.ServiceData.data(), &data, sizeof(SP_DEVINFO_DATA));
}

bool WindowsUSBService::RestoreDevInfoData(const USB::USBDeviceInfo& info, SP_DEVINFO_DATA& data) {
    if (info.ServiceData.size() != sizeof(SP_DEVINFO_DATA)) {
        return false;
    }
    memcpy(&data, info.ServiceData.data(), sizeof(SP_DEVINFO_DATA));
    return true;
}

USB::DeviceState WindowsUSBService::GetDeviceState(DWORD deviceInstance) {
    ULONG devStatus = 0, devProblemCode = 0;

    //Получить статус устройства
    if (CM_Get_DevNode_Status(
        &devStatus, 
        &devProblemCode, //Код проблемы
        deviceInstance, //Device Instance
        0) == CR_SUCCESS) {
        if (devStatus & DN_STARTED) return USB::DeviceState::ENABLED;
        else if (devProblemCode == CM_PROB_DISABLED) return USB::DeviceState::DISABLED;
    }

    return USB::DeviceState::UNDEFINED;
}

void WindowsUSBService::FillDetailInfo(USB::USBDeviceInfo& info,
    HDEVINFO hDevInfo,
    SP_DEVINFO_DATA& deviceInfoData,
    WCHAR* szDeviceInstanceID) {
    DWORD dwSize = 0, dwPropertyRegDataType = 0;
    WCHAR szDesc[1024] = { 0 };
    WCHAR szHardwareIDs[4096] = { 0 };
    WCHAR szBuffer[4096] = { 0 };
    DEVPROPTYPE ulPropertyType = 0;

    // Description
    if (SetupDiGetDeviceRegistryPropertyW(
        hDevInfo, 
        &deviceInfoData, 
        SPDRP_DEVICEDESC, //Какое свойство получить
        &dwPropertyRegDataType,  //Тип данных в реестре
        (BYTE*)szDesc,  // Буфер для данных
        sizeof(szDesc), //Размер буфера
        &dwSize) //Требуемый размер
        ) {
        info.Description = szDesc;
    }

    // Hardware IDs
    if (SetupDiGetDeviceRegistryPropertyW(hDevInfo, &deviceInfoData, SPDRP_HARDWAREID,
        &dwPropertyRegDataType, (BYTE*)szHardwareIDs, sizeof(szHardwareIDs), &dwSize)) {
        LPCWSTR pszId;
        for (pszId = szHardwareIDs;
            *pszId != L'\0' && pszId + dwSize / sizeof(WCHAR) <= szHardwareIDs + ARRAYSIZE(szHardwareIDs);
            pszId += wcslen(pszId) + 1) {
            info.HardwareIDs.push_back(pszId);
        }
    }

    // Bus Reported Device Description
    if (SetupDiGetDevicePropertyW(hDevInfo, &deviceInfoData, &MY_DEVPKEY_Device_BusReportedDeviceDesc,
        &ulPropertyType, (BYTE*)szBuffer, sizeof(szBuffer), &dwSize, 0)) {
        info.BusReportedDeviceDescription = szBuffer;
    }

    // Manufacturer
    if (SetupDiGetDevicePropertyW(hDevInfo, &deviceInfoData, &MY_DEVPKEY_Device_Manufacturer,
        &ulPropertyType, (BYTE*)szBuffer, sizeof(szBuffer), &dwSize, 0)) {
        info.Manufacturer = szBuffer;
    }

    // Friendly Name
    if (SetupDiGetDevicePropertyW(hDevInfo, &deviceInfoData, &MY_DEVPKEY_Device_FriendlyName,
        &ulPropertyType, (BYTE*)szBuffer, sizeof(szBuffer), &dwSize, 0)) {
        info.FriendlyName = szBuffer;
    }

    // Location Info
    if (SetupDiGetDevicePropertyW(hDevInfo, &deviceInfoData, &MY_DEVPKEY_Device_LocationInfo,
        &ulPropertyType, (BYTE*)szBuffer, sizeof(szBuffer), &dwSize, 0)) {
        info.LocationInfo = szBuffer;
    }

    // Display Category
    if (SetupDiGetDevicePropertyW(hDevInfo, &deviceInfoData, &MY_DEVPKEY_DeviceDisplay_Category,
        &ulPropertyType, (BYTE*)szBuffer, sizeof(szBuffer), &dwSize, 0)) {
        info.DisplayCategory = szBuffer;
    }

    std::wstring instanceStr = szDeviceInstanceID;

    // VID
    size_t vidPos = instanceStr.find(L"VID_");
    if (vidPos != std::wstring::npos) {
        vidPos += 4; // Пропускаем "VID_"
        size_t vidEnd = instanceStr.find_first_of(L"&#\\", vidPos);
        if (vidEnd != std::wstring::npos) {
            info.Vid = instanceStr.substr(vidPos, vidEnd - vidPos);
        }
        else {
            info.Vid = instanceStr.substr(vidPos);
        }
    }

    //  PID
    size_t pidPos = instanceStr.find(L"PID_");
    if (pidPos != std::wstring::npos) {
        pidPos += 4; // Пропускаем "PID_"
        size_t pidEnd = instanceStr.find_first_of(L"&#\\", pidPos);
        if (pidEnd != std::wstring::npos) {
            info.Pid = instanceStr.substr(pidPos, pidEnd - pidPos);
        }
        else {
            info.Pid = instanceStr.substr(pidPos);
        }
    }

    // MI (для составных устройств)
    size_t miPos = instanceStr.find(L"MI_");
    if (miPos != std::wstring::npos) {
        miPos += 3; // Пропускаем "MI_"
        size_t miEnd = instanceStr.find_first_of(L"&#\\", miPos);
        if (miEnd != std::wstring::npos) info.Mi = instanceStr.substr(miPos, miEnd - miPos);
        else info.Mi = instanceStr.substr(miPos);
    }
}

bool WindowsUSBService::UpdateDevices(USB::DeviceInfoSet& devices) {
    CONFIGRET status;
    SP_DEVINFO_DATA deviceInfoData = { 0 };
    WCHAR szDeviceInstanceID[MAX_DEVICE_ID_LEN] = { 0 };
    deviceInfoData.cbSize = sizeof(deviceInfoData);
    Release();

    // Получаем список всех USB устройств
    m_hDevInfo = SetupDiGetClassDevsW(
        nullptr, //GUID класса устройств (nullptr = все классы)
        USB_ENUMERATOR,  //USB
        nullptr,  //Без окна
        DIGCF_ALLCLASSES | DIGCF_PRESENT // все классы присуст устр
    );

    if (m_hDevInfo == INVALID_HANDLE_VALUE) return false;
        
    for (unsigned int i = 0; ; i++) {
        if (!SetupDiEnumDeviceInfo(m_hDevInfo, i, &deviceInfoData))
            break;

        //Получить Instance ID устройства
        status = CM_Get_Device_IDW(
            deviceInfoData.DevInst, 
            szDeviceInstanceID, //Буфер для ID
            MAX_PATH, //Длина буфера
            0 // Флаги
        );
        if (status != CR_SUCCESS) continue;
            
        std::wstring id = szDeviceInstanceID;
        USB::DeviceState state = GetDeviceState(deviceInfoData.DevInst);

        // Поиск устройства в существующем списке
        auto it = std::find_if(devices.begin(), devices.end(),
            [&id](const USB::USBDeviceInfo& info) {
                return info.InstanceID == id;
            });

        if (it != devices.end()) {
            // Устройство уже есть
            if (it->DevState == state) it->EntState = USB::EntryState::CHECKED;
            else {
                it->EntState = USB::EntryState::CHANGED_STATE;
                it->DevState = state;
            }
            StoreDevInfoData(*it, deviceInfoData);
            continue;
        }

        // Новое устройство
        USB::USBDeviceInfo info;
        info.InstanceID = id;
        info.DevState = state;
        info.EntState = USB::EntryState::NEW;
        StoreDevInfoData(info, deviceInfoData);
        FillDetailInfo(info, m_hDevInfo, deviceInfoData, szDeviceInstanceID);

        devices.push_back(std::move(info));
    }

    return true;
}

USB::ChangeStateResult WindowsUSBService::ChangeDeviceState(
    USB::USBDeviceInfo& device,
    USB::DeviceState newState)
{
    if (newState == USB::DeviceState::UNDEFINED || device.DevState == newState) return USB::ChangeStateResult::WRONG_REQUEST;
        
    if (m_hDevInfo == INVALID_HANDLE_VALUE) return USB::ChangeStateResult::NEED_USE_UPDATE;

    SP_DEVINFO_DATA devInfoData;
    if (!RestoreDevInfoData(device, devInfoData)) return USB::ChangeStateResult::UNKNOWN_ERROR;   

    SP_PROPCHANGE_PARAMS params = { 0 };
    params.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
    params.ClassInstallHeader.InstallFunction = DIF_PROPERTYCHANGE;
    params.StateChange = (newState == USB::DeviceState::DISABLED) ? DICS_DISABLE : DICS_ENABLE;
    params.Scope = DICS_FLAG_GLOBAL;

    DWORD error = 0;

    if (!SetupDiSetClassInstallParamsW(m_hDevInfo, &devInfoData,
        &params.ClassInstallHeader, sizeof(params))) {
        error = GetLastError();
    }

    if (!SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, m_hDevInfo, &devInfoData)) error = GetLastError();

    switch (error) {
    case 0:
        return USB::ChangeStateResult::OK;
    case ERROR_ACCESS_DENIED:
        return USB::ChangeStateResult::NEED_ADMIN;
    case ERROR_NOT_DISABLEABLE:
        return USB::ChangeStateResult::NOT_DISABLEABLE;
    default:
        return USB::ChangeStateResult::UNKNOWN_ERROR;
    }
}