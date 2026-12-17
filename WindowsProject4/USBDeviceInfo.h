#pragma once

//Структура данных устройства
#include <string>
#include <vector>
#include <map>
#include <mutex>

namespace USB {

    // Состояние устройства 
    enum class DeviceState {
        ENABLED,    // Устройство включено и работает
        DISABLED,   // Устройство отключено программно
        UNDEFINED   // Состояние неизвестно
    };

    // Состояние записи в списке (для отслеживания изменений)
    enum class EntryState {
        CHECKED,        // Устройство проверено, изменений нет
        UNCHECKED,      // Ещё не проверено (при обновлении)
        NEW,            // Новое устройство (только что подключено)
        CHANGED_STATE   // Состояние изменилось (вкл/выкл)
    };

    // Результат попытки изменить состояние
    enum class ChangeStateResult {
        OK,                 // Успешно
        NEED_ADMIN,         // Нужны права администратора
        NOT_DISABLEABLE,    // Устройство нельзя отключить
        WRONG_REQUEST,      // Неверный запрос
        NEED_USE_UPDATE,    // Нужно сначала обновить список
        UNKNOWN_ERROR       // Неизвестная ошибка
    };

    struct USBDeviceInfo {
        std::wstring InstanceID; 
        std::wstring Description; 
        std::vector<std::wstring> HardwareIDs;
        std::wstring BusReportedDeviceDescription;
        std::wstring Manufacturer; 
        std::wstring FriendlyName; 
        std::wstring LocationInfo;
        std::wstring DisplayCategory;
        std::wstring Vid; 
        std::wstring Pid;
        std::wstring Mi; 

        DeviceState DevState = DeviceState::UNDEFINED;
        EntryState EntState = EntryState::UNCHECKED;
        std::vector<unsigned char> ServiceData;

        std::wstring GetDisplayName() const {
            if (!BusReportedDeviceDescription.empty()) return BusReportedDeviceDescription;
            return Description;
        }
    };

    using DeviceInfoSet = std::vector<USBDeviceInfo>;
} // namespace USB
