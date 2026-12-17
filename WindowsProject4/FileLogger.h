#ifndef FILE_LOGGER_H
#define FILE_LOGGER_H

#include "ILogger.h"
#include <fstream>
#include <mutex>
#include <map>
#include <vector>

namespace USB {

    class FileLogger : public ILogger {
    public:
        explicit FileLogger(const std::wstring& logFilePath);
        ~FileLogger() override;

        void LogDeviceConnected(const USBDeviceInfo& device) override;
        void LogDeviceDisconnected(const USBDeviceInfo& device) override;
        void LogDeviceStateChanged(const USBDeviceInfo& device, DeviceState oldState, DeviceState newState) override;

        void Log(LogLevel level, const std::wstring& message) override;

        std::wstring GetDeviceLogs(const std::wstring& instanceID) const override;
        std::wstring GetAllLogs() const override;

        void Clear() override;

    private:
        std::wstring m_logFilePath;
        mutable std::mutex m_mutex;

        mutable std::map<std::wstring, std::vector<std::wstring>> m_deviceLogsCache;
        mutable bool m_cacheValid;

        void WriteToFile(const std::wstring& entry);
        std::wstring GetCurrentDateTime() const;
        std::wstring GetLogLevelString(LogLevel level) const;
        std::wstring FormatDeviceInfo(const USBDeviceInfo& device) const;
        std::wstring DeviceStateToString(DeviceState state) const;
        void RebuildCache() const;
    };

} 

#endif // FILE_LOGGER_H