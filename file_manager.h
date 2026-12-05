#pragma once
#include <windows.h>
#include <string>
#include "scene.h"

class FileManager
{
public:
    static void saveSceneDialog(HWND hWnd, const Scene& scene);
    static bool loadSceneDialog(HWND hWnd, Scene& scene);

private:
    static void saveToFile(const std::string& path, const Scene& scene);
    static void loadFromFile(const std::string& path, Scene& scene);
};