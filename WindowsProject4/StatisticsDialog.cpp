#include "StatisticsDialog.h"
#include "resource.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cmath>
#pragma comment(lib, "gdiplus.lib")
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

StatisticsDialog::StatisticsDialog(HINSTANCE hInstance)
    : m_hInstance(hInstance)
    , m_hDlg(nullptr)
    , m_gdiplusToken(0)
    , m_gdiplusInitialized(false)
    , m_totalConnections(0)
{
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::Status status = Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, nullptr);
    m_gdiplusInitialized = (status == Gdiplus::Ok);
}

StatisticsDialog::~StatisticsDialog() {
    if (m_gdiplusInitialized) Gdiplus::GdiplusShutdown(m_gdiplusToken);
}

void StatisticsDialog::Show(HWND hwndParent, const std::vector<USB::DeviceTypeStats>& statistics) {
    m_statistics = statistics;
    CalculateRelativeFrequencies();
    DialogBoxParam(m_hInstance, MAKEINTRESOURCE(IDD_STATISTICS_DIALOG), hwndParent, DialogProc, reinterpret_cast<LPARAM>(this));
}

void StatisticsDialog::CalculateRelativeFrequencies() {
    m_relativeFrequencies.clear();
    m_totalConnections = 0;

    // общее количество подключений
    for (const auto& stat : m_statistics) {
        m_totalConnections += stat.connectionCount;
    }

    if (m_totalConnections == 0) return;

    // относительные частоты
    for (const auto& stat : m_statistics) {
        double relFreq = static_cast<double>(stat.connectionCount) / m_totalConnections;
        m_relativeFrequencies.push_back(relFreq);
    }
}

INT_PTR CALLBACK StatisticsDialog::DialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    StatisticsDialog* pThis = nullptr;

    if (message == WM_INITDIALOG) {
        pThis = reinterpret_cast<StatisticsDialog*>(lParam);
        SetWindowLongPtr(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
        pThis->m_hDlg = hDlg;
        pThis->OnInitDialog(hDlg);
        return TRUE;
    }

    pThis = reinterpret_cast<StatisticsDialog*>(GetWindowLongPtr(hDlg, GWLP_USERDATA));
    if (!pThis) return FALSE;

    switch (message) {
    case WM_PAINT:
        pThis->OnPaint(hDlg);
        return TRUE;

    case WM_ERASEBKGND:
        return TRUE;
    case WM_SIZE:
        InvalidateRect(hDlg, NULL, TRUE);
        return TRUE;
    case WM_COMMAND:
        pThis->OnCommand(wParam);
        return TRUE;
    case WM_CLOSE:
        EndDialog(hDlg, 0);
        return TRUE;
    }

    return FALSE;
}

void StatisticsDialog::OnInitDialog(HWND hDlg) {
    RECT rcDialog;
    GetWindowRect(hDlg, &rcDialog);

    int dialogWidth = rcDialog.right - rcDialog.left;
    int dialogHeight = rcDialog.bottom - rcDialog.top;

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    int x = (screenWidth - dialogWidth) / 2;
    int y = (screenHeight - dialogHeight) / 2;

    SetWindowPos(hDlg, HWND_TOP, x, y, 0, 0, SWP_NOSIZE);
}

// Двойная буферизация
void StatisticsDialog::OnPaint(HWND hDlg) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hDlg, &ps);

    RECT clientRect;
    GetClientRect(hDlg, &clientRect);

    HDC hdcMem = CreateCompatibleDC(hdc);
    HBITMAP hbmMem = CreateCompatibleBitmap(hdc, clientRect.right - clientRect.left, clientRect.bottom - clientRect.top);
    HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmMem);

    DrawChartGDIPlus(hdcMem, clientRect);

    BitBlt(hdc, 0, 0, clientRect.right - clientRect.left, clientRect.bottom - clientRect.top, hdcMem, 0, 0, SRCCOPY);

    SelectObject(hdcMem, hbmOld);
    DeleteObject(hbmMem);
    DeleteDC(hdcMem);

    EndPaint(hDlg, &ps);
}

void StatisticsDialog::OnCommand(WPARAM wParam) {
    switch (LOWORD(wParam)) {
    case IDOK:
    case IDCANCEL:
        EndDialog(m_hDlg, 0);
        break;

    case IDC_CLEAR_STATS_BTN:
        if (MessageBox(m_hDlg,
            L"Вы уверены, что хотите очистить всю статистику?\n",
            L"Подтверждение",
            MB_YESNO | MB_ICONWARNING) == IDYES) {
            EndDialog(m_hDlg, IDC_CLEAR_STATS_BTN);
        }
        break;
    }
}

void StatisticsDialog::DrawChartGDIPlus(HDC hdc, const RECT& clientRect) {
    if (!m_gdiplusInitialized) {
        HBRUSH hBrush = CreateSolidBrush(RGB(240, 240, 240));
        FillRect(hdc, &clientRect, hBrush);
        DeleteObject(hBrush);
        return;
    }

    Gdiplus::Graphics graphics(hdc);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    float width = static_cast<float>(clientRect.right - clientRect.left);
    float height = static_cast<float>(clientRect.bottom - clientRect.top);

    //// Градиентный фон
    //Gdiplus::LinearGradientBrush bgBrush(
    //    Gdiplus::Point(0, 0),
    //    Gdiplus::Point(0, static_cast<int>(height)),
    //    Gdiplus::Color(255, 248, 250, 252),
    //    Gdiplus::Color(255, 232, 238, 244)
    //);

    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(255, 240, 240, 240));
    graphics.FillRectangle(&bgBrush, 0.0f, 0.0f, width, height);

    float bottomMargin = 60.0f;
    float workHeight = height - bottomMargin;

    if (m_statistics.empty()) {
        // Сообщение "Нет данных"
        Gdiplus::Font font(L"MS Shell Dlg", 24, Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush textBrush(Gdiplus::Color(150, 100, 100, 100));

        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        Gdiplus::RectF textRect(0, 0, width, workHeight);
        graphics.DrawString(L"Нет данных для отображения", -1, &font, textRect, &format, &textBrush);

        Gdiplus::Font smallFont(L"MS Shell Dlg", 12, Gdiplus::FontStyleItalic);
        Gdiplus::RectF hintRect(0, workHeight / 2 + 40, width, 50);
        graphics.DrawString(L"Подключите USB-устройства для сбора статистики",  -1, &smallFont, hintRect, &format, &textBrush);
        return;
    }

    // Заголовок
    Gdiplus::RectF titleRect(20, 10, width - 40, 60);
    DrawTitle(graphics, titleRect);

    // Область графика (слева) и таблицы частот (справа)
    float chartWidth = width * 0.62f;
    float tableWidth = width * 0.33f;

    Gdiplus::RectF chartRect(20, 50, chartWidth - 70, workHeight - 40);
   
    float tableRightMargin = 30.0f;  // отступ до правого края окна
    float tableLeft = chartRect.X + chartRect.Width + 10; // отступ между графиком и таблицей
    float tableWidth2 = width - tableRightMargin - tableLeft;

    Gdiplus::RectF tableRect(tableLeft, 80, tableWidth2, workHeight - 120);

    DrawFrequencyPolygon(graphics, chartRect);
    DrawFrequencyTable(graphics, tableRect);
}

void StatisticsDialog::DrawTitle(Gdiplus::Graphics& graphics, const Gdiplus::RectF& titleRect) {
    // Главный заголовок
    Gdiplus::Font titleFont(L"MS Shell Dlg", 18, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush titleBrush(Gdiplus::Color(255, 0, 0, 0));

    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);

    graphics.DrawString(L"Полигон относительных частот подключений USB-устройств", -1, &titleFont, titleRect, &format, &titleBrush);

    // Подзаголовок
    Gdiplus::Font subtitleFont(L"MS Shell Dlg", 11, Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush subtitleBrush(Gdiplus::Color(255, 100, 110, 125)); 

    std::wstringstream subtitle;
    subtitle << L"Всего подключений: " << m_totalConnections << L" │ Типов устройств: " << m_statistics.size();

    Gdiplus::RectF subtitleRect(titleRect.X, titleRect.Y + 32, titleRect.Width, 25);
    graphics.DrawString(subtitle.str().c_str(), -1, &subtitleFont, subtitleRect, &format, &subtitleBrush);
}

void StatisticsDialog::DrawFrequencyPolygon(Gdiplus::Graphics& graphics, const Gdiplus::RectF& chartRect) {
    if (m_relativeFrequencies.empty()) return;

    // Находим максимальную относительную частоту для масштабирования
    double maxFreq = *std::max_element(m_relativeFrequencies.begin(), m_relativeFrequencies.end());

    // Округл вверх до ближайших 0.05 или 0.1 для красивой шкалы
    double gridMax;
    if (maxFreq <= 0.1) gridMax = ceil(maxFreq * 100) / 100.0;  // До сотых
    else if (maxFreq <= 0.5) gridMax = ceil(maxFreq * 20) / 20.0;    // До 0.05
    else gridMax = ceil(maxFreq * 10) / 10.0;    // До 0.1
    if (gridMax < 0.1) gridMax = 0.1;

    // Параметры области построения
    const float leftMargin = 60;
    const float bottomMargin = 50;
    const float topMargin = 30;
    const float rightMargin = 30;

    float plotLeft = chartRect.X + leftMargin;
    float plotRight = chartRect.X + chartRect.Width - rightMargin;
    float plotTop = chartRect.Y + topMargin;
    float plotBottom = chartRect.Y + chartRect.Height - bottomMargin;
    float plotWidth = plotRight - plotLeft;
    float plotHeight = plotBottom - plotTop;

    // Фон области графика
    Gdiplus::SolidBrush plotBgBrush(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::RectF plotBgRect(plotLeft, plotTop, plotWidth, plotHeight);
    graphics.FillRectangle(&plotBgBrush, plotBgRect);

    // Рамка
    Gdiplus::Pen borderPen(Gdiplus::Color(255, 180, 185, 195), 1);
    graphics.DrawRectangle(&borderPen, plotBgRect);

    // Сетка
    DrawGrid(graphics, Gdiplus::RectF(plotLeft, plotTop, plotWidth, plotHeight), gridMax);

    // Подписи оси Y (относительная частота)
    Gdiplus::Font axisFont(L"MS Shell Dlg", 10, Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush axisBrush(Gdiplus::Color(255, 80, 85, 95));
    Gdiplus::StringFormat rightFormat;
    rightFormat.SetAlignment(Gdiplus::StringAlignmentFar);
    rightFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    int numYDivisions = 5;
    for (int i = 0; i <= numYDivisions; i++) {
        double value = (gridMax * i) / numYDivisions;
        float y = plotBottom - (plotHeight * i) / numYDivisions;

        std::wstring label = FormatPercent(value);
        Gdiplus::RectF labelRect(chartRect.X, y - 10, leftMargin - 8, 20);
        graphics.DrawString(label.c_str(), -1, &axisFont, labelRect, &rightFormat, &axisBrush);
    }

    // Название оси Y
    Gdiplus::Font axisNameFont(L"Segoe UI", 14, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush axisNameBrush(Gdiplus::Color(255, 0, 0, 0));

    // Вертикальный текст для оси Y
    Gdiplus::Matrix oldMatrix;
    graphics.GetTransform(&oldMatrix);

    graphics.TranslateTransform(chartRect.X +5, plotTop + plotHeight / 2);
    graphics.RotateTransform(-90);

    Gdiplus::StringFormat centerFormat;
    centerFormat.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFormat.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::RectF yAxisNameRect(-plotHeight / 2, -15, plotHeight, 30);
    graphics.DrawString(L"Относительная частота", -1, &axisNameFont, yAxisNameRect, &centerFormat, &axisNameBrush);

    graphics.SetTransform(&oldMatrix);

    // Вычисляем координаты точек полигона
    size_t n = m_relativeFrequencies.size();
    float pointSpacing = plotWidth / (n + 1);  // +1 для отступов по краям

    std::vector<Gdiplus::PointF> points;
    std::vector<Gdiplus::PointF> polygonPoints;  // Для заливки

    // Начальная точка на оси X (для замыкания полигона)
    float startX = plotLeft + pointSpacing;
    polygonPoints.push_back(Gdiplus::PointF(startX, plotBottom));

    for (size_t i = 0; i < n; i++) {
        float x = plotLeft + pointSpacing * (i + 1);
        float y = plotBottom - static_cast<float>((m_relativeFrequencies[i] / gridMax) * plotHeight);

        points.push_back(Gdiplus::PointF(x, y));
        polygonPoints.push_back(Gdiplus::PointF(x, y));
    }

    // Конечная точка на оси X (для замыкания полигона)
    float endX = plotLeft + pointSpacing * n;
    polygonPoints.push_back(Gdiplus::PointF(endX, plotBottom));

    ////// Заливка области под полигоном (градиент)
    //if (polygonPoints.size() >= 3) {
    //    Gdiplus::GraphicsPath path;
    //    path.AddPolygon(polygonPoints.data(), static_cast<int>(polygonPoints.size()));

    //    Gdiplus::LinearGradientBrush fillBrush(
    //        Gdiplus::PointF(plotLeft, plotTop),
    //        Gdiplus::PointF(plotLeft, plotBottom),
    //        Gdiplus::Color(255, 180, 180, 180),   // светло-серый сверху
    //        Gdiplus::Color(255, 220, 220, 220)    // очень светло-серый снизу
    //    );
    //    graphics.FillPath(&fillBrush, &path);
    //}

    // Рисуем линии полигона
    if (points.size() >= 2) {
        // Основная линия полигона
        Gdiplus::Pen linePen(Gdiplus::Color(255, 128, 128, 128), 3);
        linePen.SetLineJoin(Gdiplus::LineJoinRound);
        linePen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);

        graphics.DrawLines(&linePen, points.data(), static_cast<int>(points.size()));

        /// Пунктирные линии к оси X (от первой и последней точки)
        //Gdiplus::Pen dashPen(Gdiplus::Color(255, 128, 128, 128), 1);
        //dashPen.SetDashStyle(Gdiplus::DashStyleDash);
    //    // От первой точки вниз
    //    graphics.DrawLine(&dashPen, points.front().X, points.front().Y, points.front().X, plotBottom);
    //    // От последней точки вниз
    //    graphics.DrawLine(&dashPen, points.back().X, points.back().Y, points.back().X, plotBottom);
    }

    // Рисуем точки и подписи
    Gdiplus::Font pointLabelFont(L"MS Shell Dlg", 9, Gdiplus::FontStyleBold);
    Gdiplus::Font valueFont(L"MS Shell Dlg", 9, Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush labelBrush(Gdiplus::Color(255, 50, 55, 65));

    for (size_t i = 0; i < points.size(); i++) {
        const auto& pt = points[i];
        Gdiplus::Color color = GetColorForIndex(static_cast<int>(i));

        // Внешний круг (белая подложка)
        Gdiplus::RectF outerRect(pt.X - 8.0f, pt.Y - 8.0f, 16.0f, 16.0f);
        Gdiplus::SolidBrush outerBrush(Gdiplus::Color(255, 255, 255, 255));
        graphics.FillEllipse(&outerBrush, outerRect);

        // Цветной круг
        Gdiplus::RectF innerRect(pt.X - 6.0f, pt.Y - 6.0f, 12.0f, 12.0f);
        Gdiplus::SolidBrush pointBrush(color);
        graphics.FillEllipse(&pointBrush, innerRect);

        // Обводка точки
        Gdiplus::Pen pointPen(GetDarkerColor(color), 2.0f);
        graphics.DrawEllipse(&pointPen, innerRect);

        // Номер устройства под осью X
        std::wstringstream numLabel;
        numLabel << (i + 1);

        Gdiplus::SolidBrush numBrush(color);
        Gdiplus::RectF numRect(pt.X - 15.0f, plotBottom + 5.0f, 30.0f, 18.0f);
        graphics.DrawString(numLabel.str().c_str(), -1, &pointLabelFont, numRect, &centerFormat, &numBrush);

        // Значение частоты над точкой
        std::wstring freqLabel = FormatPercent(m_relativeFrequencies[i]);
        Gdiplus::RectF freqRect(pt.X - 25.0f, pt.Y - 25.0f, 50.0f, 18.0f);
        graphics.DrawString(freqLabel.c_str(), -1, &valueFont, freqRect, &centerFormat, &labelBrush);
    }

    // Подпись оси X
    Gdiplus::RectF xAxisNameRect(plotLeft, plotBottom + 28, plotWidth, 25);
    graphics.DrawString(L"Тип устройства", -1, &axisNameFont, xAxisNameRect, &centerFormat, &axisNameBrush);
}


void StatisticsDialog::DrawGrid(Gdiplus::Graphics& graphics, const Gdiplus::RectF& chartRect, double maxFreq) {
    // Горизонтальные линии сетки
    Gdiplus::Pen gridPen(Gdiplus::Color(50, 100, 110, 130), 1);
    gridPen.SetDashStyle(Gdiplus::DashStyleDot);

    int numDivisions = 5;
    for (int i = 1; i <= numDivisions; i++) {
        float y = chartRect.Y + chartRect.Height - (chartRect.Height * i) / numDivisions;
        graphics.DrawLine(&gridPen, chartRect.X, y, chartRect.X + chartRect.Width, y);
    }

    // Вертикальные линии сетки (по количеству устройств)
    size_t n = m_relativeFrequencies.size();
    float spacing = chartRect.Width / (n + 1);

    for (size_t i = 1; i <= n; i++) {
        float x = chartRect.X + spacing * i;
        graphics.DrawLine(&gridPen, x, chartRect.Y, x, chartRect.Y + chartRect.Height);
    }
}

void StatisticsDialog::DrawFrequencyTable(Gdiplus::Graphics& graphics, const Gdiplus::RectF& tableRect) {
    // Фон таблицы
    Gdiplus::SolidBrush tableBgBrush(Gdiplus::Color(255, 255, 255, 255));
    graphics.FillRectangle(&tableBgBrush, tableRect);

    // Рамка таблицы
    Gdiplus::Pen borderPen(Gdiplus::Color(255, 200, 205, 215), 1);
    graphics.DrawRectangle(&borderPen, tableRect);

    // Заголовок таблицы
    Gdiplus::Font titleFont(L"MS Shell Dlg", 14, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush titleBrush(Gdiplus::Color(255, 0, 0, 0));

    Gdiplus::RectF titleTextRect(tableRect.X + 10, tableRect.Y + 8, tableRect.Width - 20, 25);
    graphics.DrawString(L"Таблица частот", -1, &titleFont, titleTextRect, nullptr, &titleBrush);

    // Разделительная линия
    Gdiplus::Pen sepPen(Gdiplus::Color(255, 220, 225, 235), 1);
    graphics.DrawLine(&sepPen, tableRect.X + 10, tableRect.Y + 38, tableRect.X + tableRect.Width - 10, tableRect.Y + 38);

    // Заголовки столбцов
    Gdiplus::Font headerFont(L"MS Shell Dlg", 12, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush headerBrush(Gdiplus::Color(255, 0, 0, 0));

    float colWidth1 = 25;   // номер
    float colWidth2 = tableRect.Width - 130;  // Устройство
    float colWidth3 = 35;   // n
    float colWidth4 = 55;   // w

    float headerY = tableRect.Y + 45;
    float colX = tableRect.X + 10;

    Gdiplus::StringFormat leftFormat;
    leftFormat.SetAlignment(Gdiplus::StringAlignmentNear);

    Gdiplus::StringFormat centerFormat;
    centerFormat.SetAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::StringFormat rightFormat;
    rightFormat.SetAlignment(Gdiplus::StringAlignmentFar);

    graphics.DrawString(L"№", -1, &headerFont, Gdiplus::RectF(colX, headerY, colWidth1, 18), &centerFormat, &headerBrush);
    colX += colWidth1;

    graphics.DrawString(L"Устройство", -1, &headerFont, Gdiplus::RectF(colX, headerY, colWidth2, 18), &leftFormat, &headerBrush);
    colX += colWidth2;

    graphics.DrawString(L"n", -1, &headerFont, Gdiplus::RectF(colX, headerY, colWidth3, 18), &centerFormat, &headerBrush);
    colX += colWidth3;

    graphics.DrawString(L"w", -1, &headerFont, Gdiplus::RectF(colX, headerY, colWidth4, 18), &centerFormat, &headerBrush);

    // Разделитель после заголовка
    graphics.DrawLine(&sepPen, tableRect.X + 10, headerY + 20, tableRect.X + tableRect.Width - 10, headerY + 20);

    // Данные таблицы
    Gdiplus::Font dataFont(L"MS Shell Dlg", 12, Gdiplus::FontStyleRegular);
    Gdiplus::Font numFont(L"MS Shell Dlg", 12, Gdiplus::FontStyleBold);

    float rowY = headerY + 25;
    const float rowHeight = 24;

    size_t maxRows = static_cast<size_t>((tableRect.Height - 120) / rowHeight);
    size_t rowsToShow = (std::min)(m_statistics.size(), maxRows);

    for (size_t i = 0; i < rowsToShow; i++) {
        const auto& stat = m_statistics[i];
        Gdiplus::Color rowColor = GetColorForIndex(static_cast<int>(i));

        // Чередующийся фон строк
        if (i % 2 == 0) {
            Gdiplus::SolidBrush rowBgBrush(Gdiplus::Color(245, 245, 245));
            graphics.FillRectangle(&rowBgBrush,tableRect.X + 5, rowY - 2, tableRect.Width - 10, rowHeight);
        }

        colX = tableRect.X + 10;

        // Номер (цветной)
        Gdiplus::SolidBrush numBrush(rowColor);
        std::wstringstream numText;
        numText << (i + 1);
        graphics.DrawString(numText.str().c_str(), -1, &numFont, Gdiplus::RectF(colX, rowY, colWidth1, rowHeight), &centerFormat, &numBrush);
        colX += colWidth1;

        // Название устройства
        Gdiplus::SolidBrush dataBrush(Gdiplus::Color(255, 0, 0, 0));
        std::wstring name = TruncateText(stat.friendlyName, 30);
        graphics.DrawString(name.c_str(), -1, &dataFont, Gdiplus::RectF(colX, rowY, colWidth2, rowHeight), &leftFormat, &dataBrush);
        colX += colWidth2;

        // Абсолютная частота (n)
        std::wstringstream countText;
        countText << stat.connectionCount;
        graphics.DrawString(countText.str().c_str(), -1, &dataFont, Gdiplus::RectF(colX, rowY, colWidth3, rowHeight), &centerFormat, &dataBrush);
        colX += colWidth3;

        // Относительная частота (w)
        std::wstring freqText = FormatPercent(m_relativeFrequencies[i]);
        Gdiplus::SolidBrush freqBrush(rowColor);
        graphics.DrawString(freqText.c_str(), -1, &numFont, Gdiplus::RectF(colX, rowY, colWidth4, rowHeight), &centerFormat, &freqBrush);

        rowY += rowHeight;
    }

    // Если есть ещё данные
    if (m_statistics.size() > rowsToShow) {
        Gdiplus::SolidBrush moreBrush(Gdiplus::Color(255, 140, 145, 155));
        Gdiplus::Font moreFont(L"MS Shell Dlg", 10, Gdiplus::FontStyleItalic);

        std::wstringstream moreText;
        moreText << L"... ещё " << (m_statistics.size() - rowsToShow) << L" устройств";

        graphics.DrawString(moreText.str().c_str(), -1, &moreFont, Gdiplus::RectF(tableRect.X + 10, rowY, tableRect.Width - 20, 20), &leftFormat, &moreBrush);
        rowY += rowHeight;
    }

    // Итоговая строка
    graphics.DrawLine(&sepPen, tableRect.X + 10, rowY + 5, tableRect.X + tableRect.Width - 10, rowY + 5);

    rowY += 12;

    Gdiplus::Font totalFont(L"MS Shell Dlg", 12, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush totalBrush(Gdiplus::Color(255, 0, 0, 0));

    colX = tableRect.X + 10 + colWidth1;
    graphics.DrawString(L"ИТОГО:", -1, &totalFont, Gdiplus::RectF(colX, rowY, colWidth2, 22), &leftFormat, &totalBrush);
    colX += colWidth2;

    std::wstringstream totalCount;
    totalCount << m_totalConnections;
    graphics.DrawString(totalCount.str().c_str(), -1, &totalFont, Gdiplus::RectF(colX, rowY, colWidth3, 22), &centerFormat, &totalBrush);
    colX += colWidth3;

    graphics.DrawString(L"1.00", -1, &totalFont,Gdiplus::RectF(colX, rowY, colWidth4, 22), &centerFormat, &totalBrush);
}

Gdiplus::Color StatisticsDialog::GetColorForIndex(int index) const {
    const Gdiplus::Color colors[] = {
        Gdiplus::Color(255, 66, 133, 244),   // Blue
        Gdiplus::Color(255, 234, 67, 53),    // Red
        Gdiplus::Color(255, 52, 168, 83),    // Green
        Gdiplus::Color(255, 251, 188, 4),    // Yellow
        Gdiplus::Color(255, 171, 71, 188),   // Purple
        Gdiplus::Color(255, 0, 172, 193),    // Cyan
        Gdiplus::Color(255, 255, 112, 67),   // Orange
        Gdiplus::Color(255, 63, 81, 181),    // Indigo
        Gdiplus::Color(255, 233, 30, 99),    // Pink
        Gdiplus::Color(255, 0, 150, 136),    // Teal
        Gdiplus::Color(255, 121, 85, 72),    // Brown
        Gdiplus::Color(255, 96, 125, 139),   // Blue Grey
    };

    return colors[index % (sizeof(colors) / sizeof(colors[0]))];
}

Gdiplus::Color StatisticsDialog::GetDarkerColor(const Gdiplus::Color& color) const {
    return Gdiplus::Color(
        color.GetAlpha(),
        static_cast<BYTE>(color.GetR() * 0.7),
        static_cast<BYTE>(color.GetG() * 0.7),
        static_cast<BYTE>(color.GetB() * 0.7)
    );
}


std::wstring StatisticsDialog::TruncateText(const std::wstring& text, int maxLength) const {
    if (static_cast<int>(text.length()) <= maxLength) return text;
    return text.substr(0, maxLength - 3) + L"...";
}

std::wstring StatisticsDialog::FormatPercent(double value) const {
    std::wstringstream ss;
    ss << std::fixed << std::setprecision(2) << value;
    return ss.str();
}