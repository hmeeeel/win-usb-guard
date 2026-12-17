#include "ArduinoAuthService.h"
#include <algorithm>
#include <cstdio>

namespace USB {

    void ArduinoAuthService::DebugLog(const char* message) {
#ifdef _DEBUG
        OutputDebugStringA("[Arduino] ");
        OutputDebugStringA(message);
        OutputDebugStringA("\n");

        // Также в консоль если есть
        printf("[Arduino] %s\n", message);
#endif
    }

    void ArduinoAuthService::DebugLog(const std::string& message) {
        DebugLog(message.c_str());
    }


    ArduinoAuthService::ArduinoAuthService()
        : m_comPort(L"\\\\.\\COM5")
        , m_hSerial(INVALID_HANDLE_VALUE)
        , m_isAuthenticating(false)
        , m_cancelRequested(false)
    { 
    }

    ArduinoAuthService::ArduinoAuthService(const std::wstring& comPort)
        : m_hSerial(INVALID_HANDLE_VALUE)
        , m_isAuthenticating(false)
        , m_cancelRequested(false)
    {
        if (comPort.find(L"\\\\.\\") == 0) m_comPort = comPort;
        else m_comPort = L"\\\\.\\" + comPort;
    }

    ArduinoAuthService::~ArduinoAuthService() {
        Cancel();
        if (m_asyncThread.joinable()) m_asyncThread.join();

        ClosePort();
    }

    // ==================== Управление портом ====================
    void ArduinoAuthService::SetComPort(const std::wstring& port) {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (port.find(L"\\\\.\\") == 0) m_comPort = port;
        else m_comPort = L"\\\\.\\" + port;
    }

    std::wstring ArduinoAuthService::GetComPort() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_comPort;
    }

    bool ArduinoAuthService::IsAuthenticating() const {
        return m_isAuthenticating.load();
    }

    bool ArduinoAuthService::OpenPort() {

        if (m_hSerial != INVALID_HANDLE_VALUE) ClosePort();

        // Открываем файл-дескриптор COM-порта
        m_hSerial = CreateFileW(
            m_comPort.c_str(),           // "\\\\.\\COM5"
            GENERIC_READ | GENERIC_WRITE, // Чтение и запись
            0,                            // Не делимся доступом
            NULL,                         // Без security attributes
            OPEN_EXISTING,                // Порт должен существовать
            0,                            // Не используем overlapped I/O
            NULL
        );

        if (m_hSerial == INVALID_HANDLE_VALUE) return false;

        if (!ConfigurePort()) {
            ClosePort();
            return false;
        }

        if (!SetTimeouts()) {
            ClosePort();
            return false;
        }

        return true;
    }

    void ArduinoAuthService::ClosePort() {
        if (m_hSerial != INVALID_HANDLE_VALUE) {
            CloseHandle(m_hSerial);
            m_hSerial = INVALID_HANDLE_VALUE;
        }
    }

    bool ArduinoAuthService::ConfigurePort() {
        DCB dcb = { 0 };
        dcb.DCBlength = sizeof(dcb);

        if (!GetCommState(m_hSerial, &dcb)) return false;

        dcb.BaudRate = BAUD_RATE;
        dcb.ByteSize = 8;
        dcb.StopBits = ONESTOPBIT;
        dcb.Parity = NOPARITY;
        dcb.fDtrControl = DTR_CONTROL_ENABLE;  
        dcb.fRtsControl = RTS_CONTROL_ENABLE;
        dcb.fBinary = TRUE;
        dcb.fOutxCtsFlow = FALSE;
        dcb.fOutxDsrFlow = FALSE;
        dcb.fDsrSensitivity = FALSE;
        dcb.fOutX = FALSE;
        dcb.fInX = FALSE;
        dcb.fNull = FALSE;

        return SetCommState(m_hSerial, &dcb) != FALSE;
    }

    bool ArduinoAuthService::SetTimeouts() {
        COMMTIMEOUTS timeouts = { 0 };

        timeouts.ReadIntervalTimeout = 50;
        timeouts.ReadTotalTimeoutConstant = READ_CHUNK_TIMEOUT_MS;
        timeouts.ReadTotalTimeoutMultiplier = 0;
        timeouts.WriteTotalTimeoutConstant = 1000;
        timeouts.WriteTotalTimeoutMultiplier = 10;

        return SetCommTimeouts(m_hSerial, &timeouts) != FALSE;
    }

    void ArduinoAuthService::ClearBuffers() {
        if (m_hSerial != INVALID_HANDLE_VALUE) {
            PurgeComm(m_hSerial, PURGE_RXCLEAR | PURGE_TXCLEAR);
        }
    }

    // ==================== Коммуникация ====================

    bool ArduinoAuthService::SendCommand(const char* command) {
        if (m_hSerial == INVALID_HANDLE_VALUE) return false;

        DWORD bytesWritten = 0;
        DWORD len = static_cast<DWORD>(strlen(command));

        if (!WriteFile(m_hSerial, command, len, &bytesWritten, NULL)) return false;

        // Убеждаемся что данные отправлены
        FlushFileBuffers(m_hSerial);

        if (bytesWritten != len) return false;
        return true;
    }

    std::string ArduinoAuthService::ReadLine(DWORD timeoutMs) {
        std::string result;
        char buffer[64];
        DWORD bytesRead = 0;
        DWORD startTime = GetTickCount();

        while (GetTickCount() - startTime < timeoutMs) {
            if (m_cancelRequested.load()) return "";

            if (ReadFile(m_hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
                if (bytesRead > 0) {
                    buffer[bytesRead] = '\0';
                    result += buffer;

                    size_t newlinePos = result.find('\n');
                    if (newlinePos != std::string::npos) {
                        std::string line = result.substr(0, newlinePos);
                        line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());
                        return line;
                    }
                }
            }

            Sleep(10);
        }
        return result;
    }

    bool ArduinoAuthService::WaitForReady(DWORD timeoutMs) {
        DWORD startTime = GetTickCount();
        std::string accumulated;
        char buffer[64];
        DWORD bytesRead = 0;

        while (GetTickCount() - startTime < timeoutMs) {
            if (m_cancelRequested.load()) return false;

            if (ReadFile(m_hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
                if (bytesRead > 0) {
                    buffer[bytesRead] = '\0';
                    accumulated += buffer;

                    // Проверяем наличие READY в накопленных данных
                    if (accumulated.find("READY") != std::string::npos) return true;
                }
            }
            Sleep(50);
        }
        return false;
    }

    // ==================== Проверка доступности ====================
    bool ArduinoAuthService::IsAvailable() {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (m_isAuthenticating.load()) return true;

        if (!OpenPort()) return false;

        // ВАЖНО: Сначала очищаем буферы, ПОТОМ ждём сброса Arduino
        ClearBuffers();
        Sleep(ARDUINO_RESET_DELAY_MS);

        //  ждём READY
        bool gotReady = WaitForReady(READY_TIMEOUT_MS);

        if (!gotReady) {
            // Попробуем отправить PING
            if (SendCommand("PING\n")) {
                std::string response = ReadLine(3000);
                gotReady = (response.find("PONG") != std::string::npos);
            }
        }

        ClosePort();
        return gotReady;
    }

    // ==================== Аутентификация ====================

    AuthResult ArduinoAuthService::Authenticate() {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (m_isAuthenticating.load()) return AuthResult::COM_ERROR;

        m_isAuthenticating = true;
        m_cancelRequested = false;

        if (!OpenPort()) {
            m_isAuthenticating = false;
            return AuthResult::NOT_AVAILABLE;
        }

        ClearBuffers();
        Sleep(ARDUINO_RESET_DELAY_MS);

        if (!WaitForReady(READY_TIMEOUT_MS)) {
            ClosePort();
            m_isAuthenticating = false;
            return AuthResult::COM_ERROR;
        }

        if (m_cancelRequested.load()) {
            ClosePort();
            m_isAuthenticating = false;
            return AuthResult::CANCELLED;
        }

        Sleep(100);

        if (!SendCommand("START\n")) {
            ClosePort();
            m_isAuthenticating = false;
            return AuthResult::COM_ERROR;
        }

        AuthResult result = WaitForAuthResult(RESPONSE_TIMEOUT_MS);

        ClosePort();
        m_isAuthenticating = false;

        return result;
    }

    AuthResult ArduinoAuthService::WaitForAuthResult(DWORD timeoutMs) {
        DWORD startTime = GetTickCount();
        std::string accumulated;
        char buffer[128];
        DWORD bytesRead = 0;

        DebugLog("WaitForAuthResult: ожидание WIN/FAIL/TIMEOUT...");

        while (GetTickCount() - startTime < timeoutMs) {
            if (m_cancelRequested.load()) {
                DebugLog("WaitForAuthResult: ОТМЕНЕНО");
                return AuthResult::CANCELLED;
            }

            if (ReadFile(m_hSerial, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
                if (bytesRead > 0) {
                    buffer[bytesRead] = '\0';
                    accumulated += buffer;

                    DebugLog("Получено: " + std::string(buffer));

                    if (accumulated.find("WIN") != std::string::npos) {
                        DebugLog("WaitForAuthResult: НАЙДЕН WIN!");
                        return AuthResult::SUCCESS;
                    }

                    if (accumulated.find("TIMEOUT") != std::string::npos) {
                        DebugLog("WaitForAuthResult: НАЙДЕН TIMEOUT");
                        return AuthResult::TIMEOUT;
                    }

                    if (accumulated.find("FAIL") != std::string::npos) {
                        DebugLog("WaitForAuthResult: НАЙДЕН FAIL");
                        return AuthResult::FAILURE;
                    }
                }
            }

            Sleep(50);
        }

        DebugLog("WaitForAuthResult: TIMEOUT! Накоплено: " + accumulated);
        return AuthResult::TIMEOUT;
    }

    void ArduinoAuthService::AuthenticateAsync(AuthCallback callback) {
        if (m_asyncThread.joinable()) {
            Cancel();
            m_asyncThread.join();
        }

        m_asyncThread = std::thread([this, callback]() {
            AuthResult result = Authenticate();
            if (callback) {
                callback(result);
            }
            });
    }

    void ArduinoAuthService::Cancel() {
        m_cancelRequested = true;
    }

} // namespace USB