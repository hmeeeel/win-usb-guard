#pragma once

#include <string>
#include <functional>

namespace USB {

    // Результат аутентификации
    enum class AuthResult {
        SUCCESS,          // Пользователь выиграл игру
        FAILURE,          // Пользователь проиграл
        TIMEOUT,          // Таймаут ожидания (Arduino не ответила)
        COM_ERROR,        // Ошибка COM-порта
        NOT_AVAILABLE,    // Arduino не подключена
        CANCELLED         // Аутентификация отменена
    };

    // Конвертация результата в строку для логирования
    inline const wchar_t* AuthResultToString(AuthResult result) {
        switch (result) {
        case AuthResult::SUCCESS:       return L"SUCCESS";
        case AuthResult::FAILURE:       return L"FAILURE";
        case AuthResult::TIMEOUT:       return L"TIMEOUT";
        case AuthResult::COM_ERROR:     return L"COM_ERROR";
        case AuthResult::NOT_AVAILABLE: return L"NOT_AVAILABLE";
        case AuthResult::CANCELLED:     return L"CANCELLED";
        default:                        return L"UNKNOWN";
        }
    }

    // Callback для асинхронной аутентификации
    using AuthCallback = std::function<void(AuthResult result)>;

    // Интерфейс сервиса аутентификации через Arduino
    class IArduinoAuthService {
    public:
        virtual ~IArduinoAuthService() = default;

        // Синхронная аутентификация (блокирует поток)
        virtual AuthResult Authenticate() = 0;

        // Асинхронная аутентификация (вызывает callback по завершении)
        virtual void AuthenticateAsync(AuthCallback callback) = 0;

        // Отменить текущую аутентификацию
        virtual void Cancel() = 0;

        // Проверить доступность Arduino
        virtual bool IsAvailable() = 0;

        // Проверить, идёт ли аутентификация
        virtual bool IsAuthenticating() const = 0;

        // Установить COM-порт (например, "COM3")
        virtual void SetComPort(const std::wstring& port) = 0;

        // Получить текущий COM-порт
        virtual std::wstring GetComPort() const = 0;
    };

} // namespace USB