#pragma once

#include "USBDeviceInfo.h"
#include <string>

namespace USB {

    // Результат блокировки устройства
    enum class BlockResult {
        SUCCESS,          // Устройство заблокировано
        ALREADY_BLOCKED,  // Устройство уже заблокировано
        ACCESS_DENIED,    // Нужны права администратора
        DEVICE_NOT_FOUND, // Устройство не найдено
        NOT_DISABLEABLE,  // Устройство нельзя отключить
        ERROR_UNKNOWN     // Неизвестная ошибка
    };

    class IDeviceBlocker {
    public:
        virtual ~IDeviceBlocker() = default;

        // Заблокировать (отключить) устройство
        virtual BlockResult BlockDevice(const USBDeviceInfo& device) = 0;

        // Разблокировать (включить) устройство
        virtual BlockResult UnblockDevice(const USBDeviceInfo& device) = 0;

        // Проверить, заблокировано ли устройство
        virtual bool IsBlocked(const USBDeviceInfo& device) const = 0;
    };

} // namespace USB