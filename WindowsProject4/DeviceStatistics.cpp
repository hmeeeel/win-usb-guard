#include "DeviceStatistics.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <codecvt>

namespace USB {

    DeviceStatistics::DeviceStatistics(const std::wstring& statsFilePath): m_statsFilePath(statsFilePath){
        LoadFromFile();
    }

    DeviceStatistics::~DeviceStatistics() {
        SaveToFile();
    }

    void DeviceStatistics::RegisterDeviceConnection(const USBDeviceInfo& device) {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::wstring key = GetDeviceKey(device);

        auto it = m_statistics.find(key);
        if (it != m_statistics.end()) it->second.connectionCount++; // Устройство уже известно - увеличиваем счётчик
        else {// Новое устройство - создаём запись
            DeviceTypeStats stats;
            stats.deviceType = key;
            stats.friendlyName = GetDeviceTypeName(device);
            stats.connectionCount = 1;
            m_statistics[key] = stats;
        }

        SaveToFile();
    }

    std::vector<DeviceTypeStats> DeviceStatistics::GetAllStatistics() const {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::vector<DeviceTypeStats> result;
        result.reserve(m_statistics.size());

        for (const auto& pair : m_statistics) {
            result.push_back(pair.second);
        }

        std::sort(result.begin(), result.end(),
            [](const DeviceTypeStats& a, const DeviceTypeStats& b) {
                return a.connectionCount > b.connectionCount;
            });

        return result;
    }

    int DeviceStatistics::GetTotalConnections() const {
        std::lock_guard<std::mutex> lock(m_mutex);

        int total = 0;
        for (const auto& pair : m_statistics) {
            total += pair.second.connectionCount;
        }
        return total;
    }

    DeviceTypeStats DeviceStatistics::GetMostConnectedDevice() const {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (m_statistics.empty()) return DeviceTypeStats();

        auto maxIt = std::max_element(m_statistics.begin(), m_statistics.end(),
            [](const auto& a, const auto& b) {
                return a.second.connectionCount < b.second.connectionCount;
            });

        return maxIt->second;
    }

    void DeviceStatistics::ClearStatistics() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_statistics.clear();
        SaveToFile();
    }

    void DeviceStatistics::SaveToFile() {
        // Вызывать с уже захваченным mutex!
        std::wofstream file(m_statsFilePath, std::ios::trunc);
        if (!file.is_open()) {
            return;
        }

        file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));

        for (const auto& pair : m_statistics) {
            const auto& stats = pair.second;
            file << stats.deviceType << L"|" << stats.friendlyName << L"|" << stats.connectionCount << std::endl;
        }

        file.close();
    }

    void DeviceStatistics::LoadFromFile() {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::wifstream file(m_statsFilePath);
        if (!file.is_open()) return;

        file.imbue(std::locale(std::locale(), new std::codecvt_utf8<wchar_t>));

        std::wstring line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == L'#') continue;

            // Парсинг строки: DeviceKey|FriendlyName|ConnectionCount
            size_t pos1 = line.find(L'|');
            if (pos1 == std::wstring::npos) continue;

            size_t pos2 = line.find(L'|', pos1 + 1);
            if (pos2 == std::wstring::npos) continue;

            DeviceTypeStats stats;
            stats.deviceType = line.substr(0, pos1);
            stats.friendlyName = line.substr(pos1 + 1, pos2 - pos1 - 1);
            stats.connectionCount = std::stoi(line.substr(pos2 + 1));

            m_statistics[stats.deviceType] = stats;
        }

        file.close();
    }

    std::wstring DeviceStatistics::GetDeviceKey(const USBDeviceInfo& device) const {
        // Используем VID:PID как уникальный ключ
        if (!device.Vid.empty() && !device.Pid.empty()) return device.Vid + L":" + device.Pid;

        // Fallback: используем Description
        if (!device.Description.empty()) return device.Description;

        return L"Unknown Device";
    }

    std::wstring DeviceStatistics::GetDeviceTypeName(const USBDeviceInfo& device) const {
        if (!device.FriendlyName.empty()) return device.FriendlyName;
        if (!device.Description.empty()) return device.Description;
        if (!device.Vid.empty() && !device.Pid.empty()) return L"Device " + device.Vid + L":" + device.Pid;

        return L"Unknown Device";
    }

} 