

#include "IMainView.h"
#include "ITrayView.h"
#include "IUSBDeviceService.h"
#include "USBDeviceInfo.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include "Resource.h"
#include "ApplicationController.h"

namespace {
    std::wstring GetStatsFilePath() {
        wchar_t exePath[MAX_PATH];
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        std::wstring path = exePath;
        path = path.substr(0, path.find_last_of(L"\\/"));
        path += L"\\usb_device_statistics.txt";
        return path;
    }
}

ApplicationController::ApplicationController(

    std::unique_ptr<IMainView> view,
    std::unique_ptr<ITrayView> trayView,
    std::unique_ptr<IUSBDeviceService> service,
    std::unique_ptr<USB::ILogger> logger,
    std::unique_ptr<USB::IArduinoAuthService> authService,
    std::unique_ptr<USB::IDeviceBlocker> deviceBlocker)
    : m_view(std::move(view))
    , m_trayView(std::move(trayView))
    , m_service(std::move(service))
    , m_logger(std::move(logger))
    , m_authService(std::move(authService))
    , m_deviceBlocker(std::move(deviceBlocker))
    , m_notificationTimeout(1000)
    , m_authEnabled(true)
    , m_arduinoVid(L"2341")
   // , m_arduinoVid(L"1A86") // CH340
    , m_arduinoPid(L"")
{
    m_view->SetListener(this);
    m_trayView->SetListener(this);
    m_model.AddObserver(this);

    m_logger->Log(USB::LogLevel::INFO, L"СТАРТ");

    // Допустимость ардуино
    if (m_authService && m_authService->IsAvailable()) {
        m_logger->Log(USB::LogLevel::INFO, L"АРДУИНО доступна на " + m_authService->GetComPort());
    }
    else {
        m_logger->Log(USB::LogLevel::WARNING, L"АРДУИНО НЕДОСТУПНО");
        m_authEnabled = false;
    }

    std::wstring statsPath = GetStatsFilePath();
    m_statistics = std::make_unique<USB::DeviceStatistics>(statsPath);
    m_statisticsDialog = std::make_unique<StatisticsDialog>(m_view->GetInstance());
}

ApplicationController::~ApplicationController() {
    m_logger->Log(USB::LogLevel::INFO, L"Закрытие");

    if (m_authService) m_authService->Cancel();
    m_model.RemoveObserver(this);
    m_service->Release();
}

int ApplicationController::Run(int nCmdShow) {
    return m_view->Run(nCmdShow);
}

// ----------------------------------- Управление блокировкой ----------------------------------------------

std::wstring ApplicationController::GetDeviceKey(const USB::USBDeviceInfo& device) const {
    return device.Vid + L"_" + device.Pid;
}

bool ApplicationController::IsDeviceBlocked(const USB::USBDeviceInfo& device) const {
    std::lock_guard<std::mutex> lock(m_authMutex);
    return m_blockedDevices.find(GetDeviceKey(device)) != m_blockedDevices.end();
}

bool ApplicationController::IsDeviceBlocked(const std::wstring& instanceId) const {
    std::lock_guard<std::mutex> lock(m_authMutex);
    auto it = m_blockedDeviceInfo.find(instanceId);
    if (it != m_blockedDeviceInfo.end()) {
        std::wstring key = it->second.Vid + L"_" + it->second.Pid;
        return m_blockedDevices.find(key) != m_blockedDevices.end();
    }
    return false;
}

void ApplicationController::AddToBlockedList(const USB::USBDeviceInfo& device) {
    std::lock_guard<std::mutex> lock(m_authMutex);
    std::wstring key = GetDeviceKey(device);
    m_blockedDevices.insert(key);
    m_blockedDeviceInfo[device.InstanceID] = device;
    m_logger->Log(USB::LogLevel::INFO, L"Добавление в blocked list - device: " + key);
}

void ApplicationController::AddToBlockedList(const std::wstring& instanceId) {
    std::lock_guard<std::mutex> lock(m_authMutex);
    auto it = m_blockedDeviceInfo.find(instanceId);
    if (it != m_blockedDeviceInfo.end()) {
        std::wstring key = it->second.Vid + L"_" + it->second.Pid;
        m_blockedDevices.insert(key);
        m_logger->Log(USB::LogLevel::INFO, L"Добавление в blocked list - InstanceID: " + key);
    }
}

void ApplicationController::RemoveFromBlockedList(const USB::USBDeviceInfo& device) {
    std::lock_guard<std::mutex> lock(m_authMutex);
    std::wstring key = GetDeviceKey(device);
    m_blockedDevices.erase(key);
    m_blockedDeviceInfo.erase(device.InstanceID);
    m_logger->Log(USB::LogLevel::INFO, L"Удаление из blocked list - device: " + key);
}

void ApplicationController::RemoveFromBlockedList(const std::wstring& instanceId) {
    std::lock_guard<std::mutex> lock(m_authMutex);
    auto it = m_blockedDeviceInfo.find(instanceId);
    if (it != m_blockedDeviceInfo.end()) {
        std::wstring key = it->second.Vid + L"_" + it->second.Pid;
        m_blockedDevices.erase(key);
        m_blockedDeviceInfo.erase(instanceId);
        m_logger->Log(USB::LogLevel::INFO, L"Удаление из blocked list - InstanceID: " + key);
    }
}

bool ApplicationController::TryUnblockDevice(USB::USBDeviceInfo& device) {
    if (!m_deviceBlocker) return false;

    auto result = m_deviceBlocker->UnblockDevice(device);

    if (result == USB::BlockResult::SUCCESS) {
        RemoveFromBlockedList(device);
        device.DevState = USB::DeviceState::ENABLED;
        m_logger->Log(USB::LogLevel::INFO, L"Устройство разблокировано: " + device.GetDisplayName());
        return true;
    }
    else if (result == USB::BlockResult::ACCESS_DENIED) {
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Нужны права администратора: " + device.GetDisplayName());
        m_view->ShowError(L"Access Denied", L"Запустите от администратора.");
    }
    else {
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Не удалось разблокировать устройство: " + device.GetDisplayName());
    }

    return false;
}

// ----------------------------------- НЕМЕДЛЕННАЯ БЛОКИРОВКА -----------------------------------

bool ApplicationController::BlockDeviceImmediately(USB::USBDeviceInfo& device) {
    if (!m_deviceBlocker) {
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Блокировка не работает");
        return false;
    }

    m_logger->Log(USB::LogLevel::INFO,
        L"Немедленная блокировка устройства: " + device.GetDisplayName());

    auto result = m_deviceBlocker->BlockDevice(device);

    switch (result) {
    case USB::BlockResult::SUCCESS:
        device.DevState = USB::DeviceState::DISABLED;
        m_logger->Log(USB::LogLevel::INFO, L"Устройство заблокировано");
        return true;

    case USB::BlockResult::ALREADY_BLOCKED:
        device.DevState = USB::DeviceState::DISABLED;
        m_logger->Log(USB::LogLevel::INFO, L"Устройство уже заблокировано");
        return true;

    case USB::BlockResult::ACCESS_DENIED:
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Access denied");
        return false;

    case USB::BlockResult::NOT_DISABLEABLE:
        m_logger->Log(USB::LogLevel::WARNING, L"system device?");
        return false;

    case USB::BlockResult::DEVICE_NOT_FOUND:
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Устройство не найдено для блокировки");
        return false;

    default:
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"НЕИЗВЕСТНАЯ ОШИБКА");
        return false;
    }
}

bool ApplicationController::UnblockDeviceAfterAuth(const std::wstring& instanceId) {
    if (!m_deviceBlocker) {
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Блокировка не работает");
        return false;
    }

    USB::USBDeviceInfo deviceInfo;
    {
        std::lock_guard<std::mutex> lock(m_authMutex);
        auto it = m_blockedDeviceInfo.find(instanceId);
        if (it == m_blockedDeviceInfo.end()) {
            m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Устройство не найдено для разблокировки: " + instanceId);
            return false;
        }
        deviceInfo = it->second;
    }

    m_logger->Log(USB::LogLevel::INFO, L"Разблокировка устройства после игры: " + deviceInfo.GetDisplayName());

    auto result = m_deviceBlocker->UnblockDevice(deviceInfo);

    if (result == USB::BlockResult::SUCCESS) {
        m_logger->Log(USB::LogLevel::INFO, L"Устройство разблокировано");

        // Удаляем из списка заблокированных
        {
            std::lock_guard<std::mutex> lock(m_authMutex);
            std::wstring key = deviceInfo.Vid + L"_" + deviceInfo.Pid;
            m_blockedDevices.erase(key);
            m_blockedDeviceInfo.erase(instanceId);
        }

        // Обновляем состояние
        for (size_t i = 0; i < m_model.GetDeviceCount(); ++i) {
            auto* d = m_model.GetDeviceForUpdate(i);
            if (d && d->InstanceID == instanceId) {
                d->DevState = USB::DeviceState::ENABLED;
                break;
            }
        }
        return true;
    }
    else {
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Ошибка. После игры не разблокировалось");
        return false;
    }
}

// ----------------------------------- Ручная разблокировка -----------------------------------

void ApplicationController::OnUnblockDeviceRequested() {
    int index = m_view->GetSelectedDeviceIndex();
    if (index < 0 || index >= static_cast<int>(m_model.GetDeviceCount())) {
        m_view->ShowError(L"Не выбрано", L"Выберите устройство");
        return;
    }

    auto* device = m_model.GetDeviceForUpdate(index);
    if (!device) return;

    if (device->DevState != USB::DeviceState::DISABLED) {
        m_view->ShowError(L"Не заблокировано", L"Это устройство не заблокировано");
        return;
    }

    m_logger->Log(USB::LogLevel::INFO, L"Разблокировка для: " + device->GetDisplayName());

    if (TryUnblockDevice(*device)) {
        SendNotification(
            L"Устройство разблокировано",
            device->GetDisplayName(),
            3000
        );

        m_model.NotifyDevicesUpdated();
        UpdateDeviceInfo(index);
    }
}

// ----------------------------------- IMainViewListener -----------------------------------

void ApplicationController::OnViewInitialized() {
    m_trayView->Create(m_view->GetHandle(), m_view->GetInstance());
    m_trayView->SetListener(this);
    LoadDevices(true);
}

void ApplicationController::OnDeviceSelected(int index) {
    UpdateDeviceInfo(index);
}

void ApplicationController::OnChangeStateRequested() {
    int index = m_view->GetSelectedDeviceIndex();
    if (index < 0 || index >= static_cast<int>(m_model.GetDeviceCount()))
        return;

    auto* device = m_model.GetDeviceForUpdate(index);
    if (!device)
        return;

    USB::DeviceState oldState = device->DevState;
    USB::DeviceState newState = (oldState == USB::DeviceState::ENABLED) ? USB::DeviceState::DISABLED : USB::DeviceState::ENABLED;

    USB::ChangeStateResult result = m_service->ChangeDeviceState(*device, newState);

    switch (result) {
    case USB::ChangeStateResult::OK:
        if (newState == USB::DeviceState::DISABLED) {
            AddToBlockedList(*device);
            m_manuallyBlockedDevices.insert(device->InstanceID);
        }
        else {
            RemoveFromBlockedList(*device);
            m_manuallyBlockedDevices.erase(device->InstanceID);
        }

        m_logger->LogDeviceStateChanged(*device, oldState, newState);
        m_logger->Log(USB::LogLevel::INFO,
            L"Ручное изменение состояния устройства: " + device->GetDisplayName());
        break;

    case USB::ChangeStateResult::NEED_ADMIN:
        m_view->ShowError(L"Access denied", L"Запустите от администратора");
        m_logger->Log(USB::LogLevel::WARNING, L"Нужны права администратора: " + device->GetDisplayName());
        break;

    case USB::ChangeStateResult::NOT_DISABLEABLE:
        m_view->ShowError(L"Error", L"Устройство не может быть отключено");
        m_logger->Log(USB::LogLevel::WARNING, L"Устройство не может быть отключено: " + device->GetDisplayName());
        break;

    default:
        m_view->ShowError(L"Error", L"Неизвестная ошибка при изменении состояния устройства:");
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Неизвестная ошибка при изменении состояния устройства: " + device->GetDisplayName());
        break;
    }

    UpdateDeviceInfo(index);
}

void ApplicationController::OnRefreshRequested() {
    m_model.Clear();
    LoadDevices(true);
}

void ApplicationController::OnShowAboutRequested() {
    m_view->ShowAboutDialog();
}

void ApplicationController::OnExitRequested() {
    m_view->Close();
}

void ApplicationController::OnMinimizeToTray() {
    m_view->Hide();
}

void ApplicationController::OnShowLogsRequested() {
    std::wstring logs = m_logger->GetAllLogs();
    m_view->ShowLogsDialog(L"Все логи", logs);
}

void ApplicationController::OnShowDeviceLogsRequested() {
    int index = m_view->GetSelectedDeviceIndex();
    if (index < 0 || index >= static_cast<int>(m_model.GetDeviceCount())) {
        m_view->ShowError(L"Не выбрано", L"Выберите устройство");
        return;
    }

    const auto* device = m_model.GetDevice(index);
    if (!device) return;

    std::wstring logs = m_logger->GetDeviceLogs(device->InstanceID);
    m_view->ShowLogsDialog(L"Логи устройства: " + device->GetDisplayName(), logs);
}

// ----------------------------------- Аутентификация -----------------------------------

bool ApplicationController::IsArduinoDevice(const USB::USBDeviceInfo& device) const {
    if (!m_arduinoVid.empty() && device.Vid == m_arduinoVid) return true;

    std::wstring descLower = device.Description;
    for (auto& c : descLower) {
        c = static_cast<wchar_t>(towlower(c));
    }
    // «не найдено» = npos
    if (descLower.find(L"arduino") != std::wstring::npos) return true;

    std::wstring friendlyLower = device.FriendlyName;
    for (auto& c : friendlyLower) {
        c = static_cast<wchar_t>(towlower(c));
    }

    if (friendlyLower.find(L"arduino") != std::wstring::npos ||
        friendlyLower.find(L"ch340") != std::wstring::npos ||
        friendlyLower.find(L"ch341") != std::wstring::npos ||
        friendlyLower.find(L"ft232") != std::wstring::npos) {
        return true;
    }

    return false;
}

bool ApplicationController::IsDevicePendingAuth(const std::wstring& instanceId) const {
    std::lock_guard<std::mutex> lock(m_authMutex);
    return m_pendingAuthDevices.find(instanceId) != m_pendingAuthDevices.end();
}

// ----------------------------------- Статистика -----------------------------------

void ApplicationController::OnShowStatisticsRequested() {
    if (!m_statistics || !m_statisticsDialog) {
        m_view->ShowError(L"Ошибка", L"Система статистики недоступна");
        return;
    }

    std::vector<USB::DeviceTypeStats> stats = m_statistics->GetAllStatistics();

    if (stats.empty()) {
        MessageBox(m_view->GetHandle(),
            L"Статистика пуста.\n\n"
            L"Подключите USB-устройства для начала сбора данных.",
            L"Нет данных",
            MB_OK | MB_ICONINFORMATION);
        return;
    }

    m_statisticsDialog->Show(m_view->GetHandle(), stats);
}
void ApplicationController::HandleNewDevice(USB::USBDeviceInfo& device) {

    if (m_statistics) m_statistics->RegisterDeviceConnection(device);
    if (IsArduinoDevice(device)) return;
    if (!m_authEnabled || !m_authService) {
        m_logger->Log(USB::LogLevel::INFO, L"Игра не подключена: " + device.GetDisplayName());
        return;
    }

    if (m_authService->IsAuthenticating()) {
        m_logger->Log(USB::LogLevel::WARNING, L"Игра запущена, блокировка - " + device.GetDisplayName());

        // Блокировка устройства
        if (BlockDeviceImmediately(device)) AddToBlockedList(device);
        return;
    }

    bool blocked = BlockDeviceImmediately(device); // Устройство НЕ будет работать до прохождения аутентификации

    if (blocked) {
        AddToBlockedList(device);
        // Убедитесь, что это НЕ ручная блокировка
        m_manuallyBlockedDevices.erase(device.InstanceID);
    }

    if (!blocked) {
        m_logger->Log(USB::LogLevel::WARNING, L"Не удалось заблокировать устройство немедленно, запуск аутентификации.");
    }

    // Сохраняем информацию об устройстве для разблокировки
    {
        std::lock_guard<std::mutex> lock(m_authMutex);
        m_blockedDeviceInfo[device.InstanceID] = device;
        m_pendingAuthDevices.insert(device.InstanceID);
    }

    if (!m_authService->IsAvailable()) {
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Arduino недоступен! Устройство остаётся заблокированным.");

        SendNotification(
            L"Authentication Error",
            L"Arduino не подключен. Устройство заблокировано.\n" + device.GetDisplayName(),
            5000
        );

        // Устройство остаётся заблокированным
        {
            std::lock_guard<std::mutex> lock(m_authMutex);
            m_pendingAuthDevices.erase(device.InstanceID);
        }
        AddToBlockedList(device);
        return;
    }

    // Показываем уведомление пользователю
    SendNotification(
        L"Требуется аутентификация USB",
        L"Устройство ЗАБЛОКИРОВАНО до аутентификации!\n"
        L"Пройдите игру Simon Says на Arduino\n"
        L"У вас 60 секунд!\n"
        L"Устройство: " + device.GetDisplayName(),
        5000
    );

    std::wstring deviceInstanceId = device.InstanceID;

    //  асинхронная аутентификация
    m_authService->AuthenticateAsync(
        [this, deviceInstanceId](USB::AuthResult result) {
            OnAuthenticationComplete(deviceInstanceId, result);
        }
    );
}

void ApplicationController::OnAuthenticationComplete(const std::wstring& deviceInstanceId, USB::AuthResult result)
{
    // Удаляем из списка ожидающих
    {
        std::lock_guard<std::mutex> lock(m_authMutex);
        m_pendingAuthDevices.erase(deviceInstanceId);
    }

    std::wstring resultStr = USB::AuthResultToString(result);
    m_logger->Log(USB::LogLevel::INFO, L"Результат аутентификации для " + deviceInstanceId + L": " + resultStr);

    switch (result) {
    case USB::AuthResult::SUCCESS:
        m_logger->Log(USB::LogLevel::INFO, L"Authentication SUCCESS");

        if (UnblockDeviceAfterAuth(deviceInstanceId)) {
            SendNotification(
                L"Authentication Successful",
                L"Устройство теперь ВКЛЮЧЕНО и готово к использованию.",
                3000
            );
        }
        else {
            SendNotification(
                L"Authentication OK, но разблокировка не удалась",
                L"Сыграйте еще раз.",
                5000
            );
        }
        break;

    case USB::AuthResult::FAILURE:

        m_logger->Log(USB::LogLevel::WARNING,
            L"Authentication FAILED");

        AddToBlockedList(deviceInstanceId);
        m_manuallyBlockedDevices.erase(deviceInstanceId);
        SendNotification(
            L"Authentication Failed",
            L"Неправильная последовательность! Устройство остаётся ЗАБЛОКИРОВАННЫМ.\n"
            L"Сыграйте еще раз.",
            5000
        );
        break;

    case USB::AuthResult::TIMEOUT:
        m_logger->Log(USB::LogLevel::WARNING,
            L"Authentication TIMEOUT (60s) - device BLOCKED");

        AddToBlockedList(deviceInstanceId);
        m_manuallyBlockedDevices.erase(deviceInstanceId);
        SendNotification(
            L"Authentication Timeout",
            L"6Прошло 60 секунд! Устройство остаётся ЗАБЛОКИРОВАННЫМ.\n"
            L"Сыграйте еще раз.",
            5000
        );
        break;

    case USB::AuthResult::CANCELLED:
        m_logger->Log(USB::LogLevel::INFO, L"Authentication отменена");
        AddToBlockedList(deviceInstanceId);
        m_manuallyBlockedDevices.erase(deviceInstanceId);
        break;

    case USB::AuthResult::NOT_AVAILABLE:
        m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Arduino недоступен — устройство остаётся заблокированным");
        AddToBlockedList(deviceInstanceId);
        m_manuallyBlockedDevices.erase(deviceInstanceId);
        SendNotification(
            L"Arduino Not Available",
            L"Не удалось пройти аутентификацию. Устройство остаётся ЗАБЛОКИРОВАННЫМ.",
            5000
        );
        break;

    case USB::AuthResult::COM_ERROR:
        m_logger->Log(USB::LogLevel::ERROR_LEVEL,
            L"COM port error");
        AddToBlockedList(deviceInstanceId);
        m_manuallyBlockedDevices.erase(deviceInstanceId);
        SendNotification(
            L"Communication Error",
            L"Подключение к Arduino не удалось. Устройство остаётся ЗАБЛОКИРОВАННЫМ.",
            5000
        );
        break;
    }

    m_model.NotifyDevicesUpdated();
}

// ----------------------------------- Обработка событий устройств -----------------------------------
void ApplicationController::OnDeviceChangeEvent() {
    m_notificationTimeout = 1000;
    const unsigned int dT = 200;

    if (!m_service->UpdateDevices(m_model.GetDevicesForUpdate())) {
        HandleError();
        return;
    }

    auto& devices = m_model.GetDevicesForUpdate();

    for (int i = static_cast<int>(devices.size()) - 1; i >= 0; --i) {
        if (devices[i].EntState == USB::EntryState::UNCHECKED) {
            SendNotification(L"USB-устройство отключено", devices[i].GetDisplayName(), m_notificationTimeout);

            m_logger->LogDeviceDisconnected(devices[i]);

            // Удаляем из списка ожидающих аутентификации
            {
                std::lock_guard<std::mutex> lock(m_authMutex);
                m_pendingAuthDevices.erase(devices[i].InstanceID);
                m_blockedDeviceInfo.erase(devices[i].InstanceID);// Удаляем сохранённую информацию
            }
            m_manuallyBlockedDevices.erase(devices[i].InstanceID);
            // НЕ удаляем из m_blockedDevices (по VID+PID) - при повторном подключении устройство снова потребует аутентификацию
            m_notificationTimeout += dT;
            m_model.RemoveDeviceAt(i);
        }
    }

    for (auto& device : devices) {
        if (device.EntState == USB::EntryState::NEW) {
            SendNotification(L"Новое USB-устройство", device.GetDisplayName(), m_notificationTimeout);

            m_logger->LogDeviceConnected(device);
            m_notificationTimeout += dT;
            HandleNewDevice(device); // блок + игра
            m_model.NotifyDeviceAdded(device);
        }
        else if (device.EntState == USB::EntryState::CHANGED_STATE) {
            std::wstring title = (device.DevState == USB::DeviceState::ENABLED)
                ? L"USB-устройство включено"
                : L"USB-устройство выключено";
            SendNotification(title, device.GetDisplayName(), m_notificationTimeout);

            m_notificationTimeout += dT;
            m_model.NotifyDeviceStateChanged(device);
        }
        device.EntState = USB::EntryState::UNCHECKED;
    }

    m_model.NotifyDevicesUpdated();
}

// -------------------------------- ITrayViewListener --------------------------------
void ApplicationController::OnTrayDoubleClick() {
    OnRestoreFromTray();
}

void ApplicationController::OnTrayRightClick() {
    m_trayView->ShowContextMenu(m_view->GetHandle());
}

void ApplicationController::OnRestoreFromTray() {
    m_view->Show();
}

// -------------------------------- IDeviceModelObserver --------------------------------
void ApplicationController::OnDevicesUpdated() {
    UpdateView();
}

void ApplicationController::OnDeviceAdded(const USB::USBDeviceInfo& /*device*/) {
}

void ApplicationController::OnDeviceRemoved(const USB::USBDeviceInfo& /*device*/) {
}

void ApplicationController::OnDeviceStateChanged(const USB::USBDeviceInfo& /*device*/) {
}

// -------------------------------- Дополнительные методы --------------------------------

void ApplicationController::LoadDevices(bool silent) {
    if (!m_service->UpdateDevices(m_model.GetDevicesForUpdate())) {
        if (!silent) HandleError();
        return;
    }

    m_model.MarkAllUnchecked();
    m_model.NotifyDevicesUpdated();
}

void ApplicationController::UpdateView() {
    m_view->ClearSelection();

    std::vector<std::wstring> deviceNames;
    for (size_t i = 0; i < m_model.GetDeviceCount(); ++i) {
        const auto* device = m_model.GetDevice(i);
        if (device) {
            std::wstring name = device->Description;

            if (IsDevicePendingAuth(device->InstanceID)) name += L" [ИДЕТ АВТОРИЗАЦИЯ...]";
            else if (device->DevState == USB::DeviceState::DISABLED) name += L" [ЗАБЛОКИРОВАНО]";

            deviceNames.push_back(name);
        }
    }

    m_view->SetDeviceList(deviceNames);
}

void ApplicationController::UpdateDeviceInfo(int index) {
    if (index < 0 || index >= static_cast<int>(m_model.GetDeviceCount())) {
        m_view->ClearSelection();
        return;
    }

    const auto* device = m_model.GetDevice(index);
    if (!device) {
        m_view->ClearSelection();
        return;
    }

    m_view->SetDeviceInfo(FormatDeviceInfo(*device));

    if (device->DevState == USB::DeviceState::ENABLED) {
        m_view->SetChangeButtonText(L"Отключить устройство");
        m_view->ShowChangeButton(true);
    }
    //else if (device->DevState == USB::DeviceState::DISABLED) { // проверка на провал игры
    //    bool isAuthFailed = false;
    //    {
    //        std::lock_guard<std::mutex> lock(m_authMutex);
    //        std::wstring key = GetDeviceKey(*device);
    //        // Если устройство в списке заблокированных И НЕ в процессе аутентификации
    //        isAuthFailed = (m_blockedDevices.find(key) != m_blockedDevices.end())
    //            && (m_pendingAuthDevices.find(device->InstanceID) == m_pendingAuthDevices.end());
    //    }

    //    if (isAuthFailed) { // провалило
    //        m_view->ShowChangeButton(false);
    //    }
    //    else { // отключено вручную
    //        m_view->SetChangeButtonText(L"Включить устройство");
    //        m_view->ShowChangeButton(true);
    //    }
    //}
    else if (device->DevState == USB::DeviceState::DISABLED) {
        // Проверяем, заблокировано ли устройство вручную
        bool isManuallyBlocked = (m_manuallyBlockedDevices.find(device->InstanceID)
            != m_manuallyBlockedDevices.end());

        if (isManuallyBlocked) {
            // Ручная блокировка - показываем кнопку разблокировки
            m_view->SetChangeButtonText(L"Включить устройство");
            m_view->ShowChangeButton(true);
        }
        else {
            // Блокировка после провала аутентификации - НЕ показываем кнопку
            m_view->ShowChangeButton(false);
        }
    }
    else {
        m_view->ShowChangeButton(false);
    }
}

std::wstring ApplicationController::FormatDeviceInfo(const USB::USBDeviceInfo& device) {
    std::wstringstream stream;
    const wchar_t* end = L"\r\n";

    stream << L"InstanceID: " << device.InstanceID << end;

    if (device.DevState == USB::DeviceState::ENABLED)
        stream << L"State: ENABLED" << end;
    else if (device.DevState == USB::DeviceState::DISABLED)
        stream << L"State: DISABLED (BLOCKED)" << end;

    if (!device.Description.empty())
        stream << L"Description: " << device.Description << end;

    if (!device.BusReportedDeviceDescription.empty())
        stream << L"Bus Reported: " << device.BusReportedDeviceDescription << end;

    if (!device.Manufacturer.empty())
        stream << L"Manufacturer: " << device.Manufacturer << end;

    if (!device.FriendlyName.empty())
        stream << L"Friendly Name: " << device.FriendlyName << end;

    if (!device.LocationInfo.empty())
        stream << L"Location: " << device.LocationInfo << end;

    if (!device.Vid.empty())
        stream << end << L"VID: " << device.Vid << end;

    if (!device.Pid.empty())
        stream << L"PID: " << device.Pid << end;

    if (!device.Mi.empty())
        stream << L"MI: " << device.Mi << end;

    stream << end;
    if (IsDevicePendingAuth(device.InstanceID)) {
        stream << L"                                  " << end;
        stream << L" AUTHENTICATION IN PROGRESS       " << end;
        stream << L"Ограничение по времени: 60 секунд " << end;
        stream << L"                                  " << end;
    }
    else if (IsDeviceBlocked(device)) {
        stream << L"                                  " << end;
        stream << L" BLOCKED - AUTHENTICATION FAILED  " << end;
        stream << L" Device Key: " << GetDeviceKey(device) << end;
        stream << L"                                  " << end;
    }

    return stream.str();
}

void ApplicationController::SendNotification(const std::wstring& title,
    const std::wstring& text,
    unsigned int timeout) {
    m_trayView->ShowNotification(title, text, timeout);
}

void ApplicationController::HandleError() {
    m_logger->Log(USB::LogLevel::ERROR_LEVEL, L"Не удалось получить информацию об устройстве.");
    m_view->ShowError(L"Error", L"Невозможно получить информацию об устройствах");
    m_view->Close();
}

