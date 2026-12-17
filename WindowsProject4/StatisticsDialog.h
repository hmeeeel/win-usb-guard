#ifndef STATISTICS_DIALOG_H
#define STATISTICS_DIALOG_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <objidl.h>      
#include <gdiplus.h>
#include <vector>
#include <string>
#include "DeviceStatistics.h"

#pragma comment(lib, "gdiplus.lib")

class StatisticsDialog {
public:
    StatisticsDialog(HINSTANCE hInstance);
    ~StatisticsDialog();

    void Show(HWND hwndParent, const std::vector<USB::DeviceTypeStats>& statistics);

private:
    HINSTANCE m_hInstance;
    HWND m_hDlg;
    std::vector<USB::DeviceTypeStats> m_statistics;

    // Относительные частоты
    std::vector<double> m_relativeFrequencies;
    int m_totalConnections;

    // GDI+ 
    ULONG_PTR m_gdiplusToken;
    bool m_gdiplusInitialized;

    static INT_PTR CALLBACK DialogProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);

    void OnInitDialog(HWND hDlg);
    void OnPaint(HWND hDlg);
    void OnCommand(WPARAM wParam);

    // Вычисление относительных частот
    void CalculateRelativeFrequencies();

    // Отрисовка
    void DrawChartGDIPlus(HDC hdc, const RECT& clientRect);
    void DrawTitle(Gdiplus::Graphics& graphics, const Gdiplus::RectF& titleRect);
    void DrawFrequencyPolygon(Gdiplus::Graphics& graphics, const Gdiplus::RectF& chartRect);
    void DrawAxes(Gdiplus::Graphics& graphics, const Gdiplus::RectF& chartRect, double maxFreq);
    void DrawGrid(Gdiplus::Graphics& graphics, const Gdiplus::RectF& chartRect, double maxFreq);
    void DrawLegend(Gdiplus::Graphics& graphics, const Gdiplus::RectF& legendRect);
    void DrawFrequencyTable(Gdiplus::Graphics& graphics, const Gdiplus::RectF& tableRect);

    // Вспомогательные функции
    Gdiplus::Color GetColorForIndex(int index) const;
    Gdiplus::Color GetDarkerColor(const Gdiplus::Color& color) const;
    std::wstring TruncateText(const std::wstring& text, int maxLength) const;
    std::wstring FormatPercent(double value) const;
};

#endif // STATISTICS_DIALOG_H