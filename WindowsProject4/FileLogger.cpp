#include <sstream>
#include <iomanip>
#include <chrono>
#include <codecvt>
#include "FileLogger.h"
#include <fstream> 

namespace USB {

    FileLogger::FileLogger(const std::wstring& logFilePath): m_logFilePath(logFilePath) , m_cacheValid(false)
    {
        std::wofstream file(m_logFilePath, std::ios::app);
        if (file.is_open()) {
            file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));
            file << L"---------- USB Device Logger Started " << GetCurrentDateTime() << L" ----------" << std::endl;
            file.close();
        }
    }

    FileLogger::~FileLogger() {
        std::lock_guard<std::mutex> lock(m_mutex);
        std::wofstream file(m_logFilePath, std::ios::app);
        if (file.is_open()) {
            file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));
            file << L"---------- USB Device Logger Stopped " << GetCurrentDateTime() << L" ----------" << std::endl << std::endl;
            file.close();
        }
    }

    void FileLogger::LogDeviceConnected(const USBDeviceInfo& device) {
        std::wstringstream ss;
        ss << L"[" << GetCurrentDateTime() << L"] [CONNECTED] "
            << device.GetDisplayName() << std::endl << FormatDeviceInfo(device)
            << L"------------------------------------------------------------------" << std::endl;

        WriteToFile(ss.str());
    }

    void FileLogger::LogDeviceDisconnected(const USBDeviceInfo& device) {
        std::wstringstream ss;
        ss << L"[" << GetCurrentDateTime() << L"] [DISCONNECTED] "
            << device.GetDisplayName() << std::endl  << L"  InstanceID: " << device.InstanceID << std::endl
            << L"------------------------------------------------------------------" << std::endl;

        WriteToFile(ss.str());
    }

    void FileLogger::LogDeviceStateChanged(const USBDeviceInfo& device,
        DeviceState oldState,
        DeviceState newState) {
        std::wstringstream ss;
        ss << L"[" << GetCurrentDateTime() << L"] [STATE CHANGED] "
            << device.GetDisplayName() << std::endl
            << L"  Old State: " << DeviceStateToString(oldState) << std::endl
            << L"  New State: " << DeviceStateToString(newState) << std::endl
            << L"  InstanceID: " << device.InstanceID << std::endl
            << L"------------------------------------------------------------------" << std::endl;

        WriteToFile(ss.str());
    }

    void FileLogger::Log(LogLevel level, const std::wstring& message) {
        std::wstringstream ss;
        ss << L"[" << GetCurrentDateTime() << L"] [" << GetLogLevelString(level) << L"] " << message << std::endl;

        WriteToFile(ss.str());
    }

    std::wstring FileLogger::GetDeviceLogs(const std::wstring& instanceID) const {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (!m_cacheValid) RebuildCache();

        auto it = m_deviceLogsCache.find(instanceID);
        if (it != m_deviceLogsCache.end()) {
            std::wstringstream result;
            result << L"--- Logs for device: " << instanceID << L" ---" << std::endl << std::endl;

            for (const auto& entry : it->second) {
                result << entry << std::endl;
            }

            return result.str();
        }

        return L"No logs found for device: " + instanceID;
    }

    std::wstring FileLogger::GetAllLogs() const {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::wifstream file(m_logFilePath);
        if (!file.is_open()) return L"Unable to open log file";

        file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));

        std::wstringstream buffer;
        buffer << file.rdbuf();
        file.close();

        return buffer.str();
    }

    void FileLogger::Clear() {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::wofstream file(m_logFilePath, std::ios::trunc);
        if (file.is_open()) {
            file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));
            file << L"---------- Log Cleared " << GetCurrentDateTime() << L" ----------" << std::endl;
            file.close();
        }

        m_deviceLogsCache.clear();
        m_cacheValid = false;
    }

    void FileLogger::WriteToFile(const std::wstring& entry) {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::wofstream file(m_logFilePath, std::ios::app);
        if (file.is_open()) {
            file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));
            file << entry;
            file.close();
        }
        m_cacheValid = false; 
    }

    std::wstring FileLogger::GetCurrentDateTime() const {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::tm tm;
        localtime_s(&tm, &time);
        std::wstringstream ss;
        ss << std::put_time(&tm, L"%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    std::wstring FileLogger::GetLogLevelString(LogLevel level) const {
        switch (level) {
        case LogLevel::INFO: return L"INFO";
        case LogLevel::WARNING: return L"WARNING";
        case LogLevel::ERROR_LEVEL: return L"ERROR";
        default: return L"UNKNOWN";
        }
    }

    std::wstring FileLogger::FormatDeviceInfo(const USBDeviceInfo& device) const {
        std::wstringstream ss;

        ss << L"  InstanceID: " << device.InstanceID << std::endl;
        ss << L"  State: " << DeviceStateToString(device.DevState) << std::endl;

        if (!device.Description.empty()) ss << L"  Description: " << device.Description << std::endl;
        if (!device.Manufacturer.empty())ss << L"  Manufacturer: " << device.Manufacturer << std::endl;
        if (!device.FriendlyName.empty()) ss << L"  Friendly Name: " << device.FriendlyName << std::endl;
        if (!device.Vid.empty()) ss << L"  VID: " << device.Vid << std::endl;
        if (!device.Pid.empty()) ss << L"  PID: " << device.Pid << std::endl;
        if (!device.LocationInfo.empty()) ss << L"  Location: " << device.LocationInfo << std::endl;

        return ss.str();
    }

    std::wstring FileLogger::DeviceStateToString(DeviceState state) const {
        switch (state) {
        case DeviceState::ENABLED: return L"ENABLED";
        case DeviceState::DISABLED: return L"DISABLED";
        case DeviceState::UNDEFINED: return L"UNDEFINED";
        default: return L"UNKNOWN";
        }
    }

    void FileLogger::RebuildCache() const { // Кэш логов для быстрого поиска по устройствам
        m_deviceLogsCache.clear();

        std::wifstream file(m_logFilePath);
        if (!file.is_open()) {
            m_cacheValid = true;
            return;
        }

        file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));

        std::wstring line;
        std::wstring currentInstanceID;
        std::vector<std::wstring> currentBlock;

        while (std::getline(file, line)) {
            // Ищем InstanceID в строке
            size_t pos = line.find(L"InstanceID: ");
            if (pos != std::wstring::npos) {
                currentInstanceID = line.substr(pos + 12);
                // Убираем пробелы в конце
                currentInstanceID.erase(currentInstanceID.find_last_not_of(L" \t\r\n") + 1);
            }

            currentBlock.push_back(line);

            // Если встретили разделитель, сохраняем блок
            if (line.find(L"--------") != std::wstring::npos && !currentInstanceID.empty()) {
                m_deviceLogsCache[currentInstanceID].insert(
                    m_deviceLogsCache[currentInstanceID].end(),
                    currentBlock.begin(),
                    currentBlock.end()
                );
                currentBlock.clear();
                currentInstanceID.clear();
            }
        }

        file.close();
        m_cacheValid = true;
    }

} 