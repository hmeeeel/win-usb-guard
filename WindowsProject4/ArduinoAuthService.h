#pragma once

#include "IArduinoAuthService.h"
#include <Windows.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <string>

namespace USB {

    class ArduinoAuthService : public IArduinoAuthService {
    public:
        ArduinoAuthService();
        explicit ArduinoAuthService(const std::wstring& comPort);
        ~ArduinoAuthService() override;

        // Запрет копирования
        ArduinoAuthService(const ArduinoAuthService&) = delete;
        ArduinoAuthService& operator=(const ArduinoAuthService&) = delete;

        // IArduinoAuthService implementation
        AuthResult Authenticate() override;
        void AuthenticateAsync(AuthCallback callback) override;
        void Cancel() override;
        bool IsAvailable() override;
        bool IsAuthenticating() const override;
        void SetComPort(const std::wstring& port) override;
        std::wstring GetComPort() const override;

    private:
        bool OpenPort();
        void ClosePort();
        bool ConfigurePort();
        bool SetTimeouts();

        bool SendCommand(const char* command);
        std::string ReadLine(DWORD timeoutMs);
        bool WaitForReady(DWORD timeoutMs);
        void ClearBuffers();

        // Отладочный вывод
        void DebugLog(const char* message);
        void DebugLog(const std::string& message);

        std::wstring m_comPort; // имя
        HANDLE m_hSerial; // // Дескриптор COM-порта

        mutable std::mutex m_mutex;
        std::atomic<bool> m_isAuthenticating; // Флаг процесса аутентификации
        std::atomic<bool> m_cancelRequested; // Флаг отмены операции
        std::thread m_asyncThread; // Поток для асинхронной работы

        // ===== КОНСТАНТЫ =====
        static constexpr DWORD BAUD_RATE = 9600;
        static constexpr DWORD ARDUINO_RESET_DELAY_MS = 2500;  // Ожидание перезагрузки Arduino
        static constexpr DWORD READY_TIMEOUT_MS = 6000;
        static constexpr DWORD RESPONSE_TIMEOUT_MS = 130000;   // 2+ минуты (60 сек игра + запас)
        static constexpr DWORD READ_CHUNK_TIMEOUT_MS = 100;

        AuthResult WaitForAuthResult(DWORD timeoutMs);
    };

} // namespace USB