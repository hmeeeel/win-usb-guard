#ifndef RESOURCE_H
#define RESOURCE_H

// Dialog IDs
#define IDD_MAIN_DIALOG         101
#define IDD_ABOUT_DIALOG        102
#define IDD_LOGS_DIALOG         105
#define IDD_STATISTICS_DIALOG   106  // НОВОЕ

// Icons
#define IDI_WINDOWSPROJECT4     107
#define IDI_MAIN_ICON           IDI_WINDOWSPROJECT4
#define IDI_SMALL               108

// Menus
#define IDR_TRAY_MENU           104

// Control IDs
#define IDC_DEVICE_LIST         1001
#define IDC_INFO_EDIT           1002
#define IDC_CHANGE_STATE_BTN    1003
#define IDC_STATIC_INFO         1004
#define IDC_SHOW_LOGS_BTN       1005
#define IDC_SHOW_DEVICE_LOGS_BTN 1006
#define IDC_LOGS_EDIT           1007
#define IDC_SHOW_STATISTICS_BTN 1008  // НОВОЕ
#define IDC_CLEAR_STATS_BTN     1009  // НОВОЕ

// Menu Command IDs
#define IDM_SHOW                40001
#define IDM_UPDATE              40002
#define IDM_ABOUT               40003
#define IDM_EXIT                40004
#define IDM_SHOW_LOGS           40005
#define IDM_SHOW_STATISTICS     40006  // НОВОЕ

// System menu
#define IDM_ABOUTBOX            0x0010

// String table
#define IDS_APP_TITLE           1
#define IDS_ABOUTBOX            2

// Custom messages
#define WM_TRAYICON             (WM_USER + 100)
#define ID_TRAY_ICON            1

// Static control
#ifndef IDC_STATIC
#define IDC_STATIC              (-1)
#endif

// Other IDs
#define IDC_WINDOWSPROJECT4     109
#endif // RESOURCE_H

