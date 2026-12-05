#include "file_manager.h"
#include <commdlg.h>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <iomanip>
#include <limits>
#include <memory>
#pragma comment(lib, "Comdlg32.lib")

namespace
{
    std::string wideToNarrow(const wchar_t* wstr)
    {
        if (!wstr) return {};

        int size = WideCharToMultiByte(CP_ACP, 0, wstr, -1, nullptr, 0, nullptr, nullptr);

        if (size <= 0)
            return {};

        std::string res(size, '\0');

        WideCharToMultiByte(CP_ACP, 0, wstr, -1, &res[0], size, nullptr, nullptr);

        res.pop_back();
        return res;
    }

    std::wstring narrowToWide(const char* str)
    {
        if (!str) return {};

        int size = MultiByteToWideChar(CP_ACP, 0, str, -1, nullptr, 0);

        if (size <= 0)
            return {};

        std::wstring res(size, L'\0');

        MultiByteToWideChar(CP_ACP, 0, str, -1, &res[0], size);

        res.pop_back();
        return res;
    }

    void showErrorBox(HWND hWnd, const std::exception& e)
    {
        std::wstring msg = narrowToWide(e.what());
        MessageBoxW(hWnd, msg.c_str(), L"Помилка", MB_OK | MB_ICONERROR);
    }
}

void FileManager::saveToFile(const std::string& path, const Scene& scene)
{
    std::ofstream out(path);
    if (!out.is_open())
        throw std::runtime_error("Не вдалося відкрити файл для запису");

    out << std::setprecision(std::numeric_limits<double>::max_digits10);

    out << scene.count() << "\n";

    for (int i = 0; i < scene.count(); i++)
    {
        const Surface& surface = scene.surfaceAt(i);
        const SurfaceRange& r = surface.getRange();

        out << surface.getFormula() << "\n";
        out << r.xMin << " " << r.xMax << " " << r.yMin << " " << r.yMax << " " << r.step << " "  << scene.colorAt(i) << "\n";
    }

    out.close();

    if (!out)
        throw std::runtime_error("Помилка під час збереження файлу");
}

void FileManager::loadFromFile(const std::string& path, Scene& scene)
{
    std::ifstream in(path);
    if (!in.is_open())
        throw std::runtime_error("Не вдалося відкрити файл для зчитування");

    int count = 0;
    if (!(in >> count) || count < 0)
        throw std::runtime_error("Неправильний файл");

    Scene loaded;

    for (int i = 0; i < count; i++)
    {
        std::string formula;
        std::getline(in >> std::ws, formula);

        double xMin, xMax, yMin, yMax, step;
        unsigned long color;
        if (!(in >> xMin >> xMax >> yMin >> yMax >> step >> color))
            throw std::runtime_error("Неправильний файл");

        auto surface = std::make_unique<Surface>(formula);
        surface->calculatePoints(xMin, xMax, yMin, yMax, step);
        loaded.add(std::move(surface), static_cast<COLORREF>(color));
    }

    scene = std::move(loaded);
}

void FileManager::saveSceneDialog(HWND hWnd, const Scene& scene)
{
    wchar_t filePath[MAX_PATH] = L"surface.txt";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = L"Text Surface Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (GetSaveFileNameW(&ofn))
    {
        try
        {
            saveToFile(wideToNarrow(filePath), scene);
            MessageBoxW(hWnd, L"Збережено.", L"Збереження", MB_OK | MB_ICONINFORMATION);
        }
        catch (const std::exception& e)
        {
            showErrorBox(hWnd, e);
        }
    }
}

bool FileManager::loadSceneDialog(HWND hWnd, Scene& scene)
{
    wchar_t filePath[MAX_PATH] = {};
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = L"Text Surface Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameW(&ofn))
        return false;

    try
    {
        loadFromFile(wideToNarrow(filePath), scene);
        return true;
    }
    catch (const std::exception& e)
    {
        showErrorBox(hWnd, e);
        return false;
    }
}