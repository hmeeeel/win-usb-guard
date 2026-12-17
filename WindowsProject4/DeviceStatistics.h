#ifndef DEVICE_STATISTICS_H
#define DEVICE_STATISTICS_H

#include <string>
#include <map>
#include <mutex>
#include <vector>
#include "USBDeviceInfo.h"

namespace USB {

    struct DeviceTypeStats {
        std::wstring deviceType;  // VID:PID или описание
        std::wstring friendlyName;
        int connectionCount;

        DeviceTypeStats() : connectionCount(0) {}
    };

    class DeviceStatistics {
    public:
        explicit DeviceStatistics(const std::wstring& statsFilePath);
        ~DeviceStatistics();

        // Регистрация подключения устройства
        void RegisterDeviceConnection(const USBDeviceInfo& device);

        // Получение статистики
        std::vector<DeviceTypeStats> GetAllStatistics() const;
        int GetTotalConnections() const;
        DeviceTypeStats GetMostConnectedDevice() const;

        // Очистка статистики
        void ClearStatistics();

        // Сохранение/загрузка
        void SaveToFile();
        void LoadFromFile();

    private:
        std::wstring m_statsFilePath;
        mutable std::mutex m_mutex;

        // Карта: ключ устройства (VID:PID) -> статистика
        std::map<std::wstring, DeviceTypeStats> m_statistics;

        // Получение ключа устройства для статистики
        std::wstring GetDeviceKey(const USBDeviceInfo& device) const;

        // Получение типа устройства для отображения
        std::wstring GetDeviceTypeName(const USBDeviceInfo& device) const;
    };

} 

#endif // DEVICE_STATISTICS_H