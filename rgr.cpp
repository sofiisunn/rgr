// rgr.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "rgr.h"
#include "surface.h"
#include "scene.h"
#include "file_manager.h"
#include <commdlg.h>
#include <windowsx.h>
#include <memory>
#include <cwchar>
#include <cmath>
#include <exception>

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

bool appendSurfaceMode = false;
COLORREF selectedColor = RGB(40, 100, 180);
Scene scene;

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

INT_PTR CALLBACK SurfaceDialogProc(
    HWND hDlg,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_RGR, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_RGR));

    MSG msg;

    // Main message loop:
    BOOL result;

    while ((result = GetMessage(&msg, nullptr, 0, 0)) > 0)
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    if (result == -1)
        return -1;

    return (int)msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_RGR));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_RGR);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // Store instance handle in our global variable

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
       CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
       return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // Parse the menu selections:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case ID_SURFACE_SETTINGS:
                appendSurfaceMode = false;
                DialogBoxW(hInst, MAKEINTRESOURCEW(IDD_SURFACE_DIALOG), hWnd, SurfaceDialogProc);
                break;
            case ID_ADD_SURFACE:
                appendSurfaceMode = true;
                DialogBoxW(hInst, MAKEINTRESOURCEW(IDD_SURFACE_DIALOG), hWnd, SurfaceDialogProc);
                break;
            case ID_SAVE_SURFACE:
                if (scene.isEmpty())
                    MessageBoxW(hWnd, L"Спочатку побудуйте поверхню.",
                        L"Збереження", MB_OK | MB_ICONINFORMATION);
                else
                    FileManager::saveSceneDialog(hWnd, scene);
                break;
            case ID_LOAD_SURFACE:
                if (FileManager::loadSceneDialog(hWnd, scene))
                    InvalidateRect(hWnd, nullptr, TRUE);
                break;
            case ID_CLEAR_SURFACE:
                scene.clear();
                InvalidateRect(hWnd, nullptr, TRUE);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);

            RECT rect;
            GetClientRect(hWnd, &rect);
            int width = rect.right;
            int height = rect.bottom;


            HDC memDC = CreateCompatibleDC(hdc);

            if (!memDC)
            {
                EndPaint(hWnd, &ps);
                return 0;
            }

            HBITMAP bitmap = CreateCompatibleBitmap(hdc, width, height);

            if (!bitmap)
            {
                DeleteDC(memDC);
                EndPaint(hWnd, &ps);
                return 0;
            }

            HGDIOBJ oldBitmap = SelectObject(memDC, bitmap);

            if (oldBitmap == nullptr || oldBitmap == HGDI_ERROR)
            {
                DeleteObject(bitmap);
                DeleteDC(memDC);
                EndPaint(hWnd, &ps);
                return 0;
            }

            FillRect(memDC, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
            scene.draw(memDC, width, height);

            BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

            SelectObject(memDC, oldBitmap);
            DeleteObject(bitmap);
            DeleteDC(memDC);

            EndPaint(hWnd, &ps);
        }
        break;
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEWHEEL:
        {
            POINT mouse = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(hWnd, &mouse);

            RECT rect;
            GetClientRect(hWnd, &rect);

            scene.zoomAt(GET_WHEEL_DELTA_WPARAM(wParam) > 0,
                mouse.x, mouse.y, rect.right, rect.bottom);

            InvalidateRect(hWnd, nullptr, TRUE);
        }
        break;
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
     return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

bool readNumber(HWND hDlg, int controlId, double& value)
{
    wchar_t text[64];
    GetDlgItemTextW(hDlg, controlId, text, 64);

    wchar_t* end = nullptr;
    value = wcstod(text, &end);

    if (end == text || *end != L'\0' || !std::isfinite(value))
    {
        MessageBoxW(hDlg, L"Введіть число в усі поля меж і кроку.",
            L"Помилка", MB_OK | MB_ICONERROR);
        return false;
    }

    return true;
}

INT_PTR CALLBACK SurfaceDialogProc(
    HWND hDlg,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
    {
        if (LOWORD(wParam) == IDD_BUTTON_COLOR)
        {
            static COLORREF customColors[16] = {};

            CHOOSECOLORW colorDialog = {};
            colorDialog.lStructSize = sizeof(colorDialog);
            colorDialog.hwndOwner = hDlg;
            colorDialog.lpCustColors = customColors;
            colorDialog.rgbResult = selectedColor;
            colorDialog.Flags = CC_FULLOPEN | CC_RGBINIT;

            if (ChooseColorW(&colorDialog))
            {
                selectedColor = colorDialog.rgbResult;
            }

            return TRUE;
        }

        if (LOWORD(wParam) == IDOK)
        {
            double xMin, xMax, yMin, yMax, step;

            if (!readNumber(hDlg, IDC_EDIT_XMIN, xMin) ||
                !readNumber(hDlg, IDC_EDIT_XMAX, xMax) ||
                !readNumber(hDlg, IDC_EDIT_YMIN, yMin) ||
                !readNumber(hDlg, IDC_EDIT_YMAX, yMax) ||
                !readNumber(hDlg, IDC_EDIT_STEP, step))
            {
                return TRUE;
            }

            wchar_t formulaBuffer[256];
            GetDlgItemTextW(hDlg, ID_EDIT_FUNCTION, formulaBuffer, 256);

            char formula[256] = {};
            WideCharToMultiByte(CP_ACP, 0, formulaBuffer, -1,
                formula, sizeof(formula), nullptr, nullptr);

            try
            {
                auto newSurface = std::make_unique<Surface>(formula);

                newSurface->calculatePoints(
                    xMin, xMax, yMin, yMax, step
                );

                if (!appendSurfaceMode)
                    scene.clear();

                scene.add(std::move(newSurface), selectedColor);

                HWND hMainWindow = GetParent(hDlg);
                InvalidateRect(hMainWindow, nullptr, TRUE);

                EndDialog(hDlg, IDOK);
                return TRUE;
            }
            catch (const std::exception& error)
            {
                MessageBoxA(hDlg, error.what(),
                    "Помилка побудови", MB_OK | MB_ICONERROR);
                return TRUE;
            }
        }

        if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }

        break;
    }
    }

    return FALSE;
}