#ifndef ILOGGER_H
#define ILOGGER_H

#include <string>
#include "USBDeviceInfo.h"

namespace USB {

    enum class LogLevel {
        INFO,
        WARNING,
        ERROR_LEVEL
    };

    class ILogger {
    public:
        virtual ~ILogger() = default;

        // Логирование событий устройств
        virtual void LogDeviceConnected(const USBDeviceInfo& device) = 0;
        virtual void LogDeviceDisconnected(const USBDeviceInfo& device) = 0;
        virtual void LogDeviceStateChanged(const USBDeviceInfo& device, DeviceState oldState, DeviceState newState) = 0;

        // Общее логирование
        virtual void Log(LogLevel level, const std::wstring& message) = 0;

        // Получение логов
        virtual std::wstring GetDeviceLogs(const std::wstring& instanceID) const = 0;
        virtual std::wstring GetAllLogs() const = 0;

        // Очистка логов
        virtual void Clear() = 0;
    };

} 

#endif // ILOGGER_H