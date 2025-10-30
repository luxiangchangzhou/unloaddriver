#include <Windows.h>
#include <stdio.h>
#include <strsafe.h>
#include <setupapi.h>
#include <tchar.h>

#pragma comment(lib,"Setupapi.lib")


const wchar_t* GetFileNameFromPathW(const wchar_t* path) {
    if (!path) return NULL;

    // 查找最后一个 '\\' 或 '/'
    const wchar_t* slash = wcsrchr(path, L'/');
    const wchar_t* backslash = wcsrchr(path, L'\\');

    // 取最大位置
    const wchar_t* separator = (slash > backslash) ? slash : backslash;

    // 返回分隔符后的位置，或原始路径
    return separator ? (separator + 1) : path;
}

int wmain(int argc, PWSTR* argv) {

    TCHAR FindName[MAX_PATH];
    HANDLE hFind = INVALID_HANDLE_VALUE;
    WIN32_FIND_DATA wfd;

    if (argc != 2) {
        printf("invalid input\n");
        return -1;
    }


    if (!GetWindowsDirectory(FindName, ARRAYSIZE(FindName)) ||
            FAILED(StringCchCat(FindName, ARRAYSIZE(FindName), TEXT("\\INF\\OEM*.INF")))) {
        printf("failed\n");
        return -1;
    }

    hFind = FindFirstFile(FindName, &wfd);
    if (hFind == INVALID_HANDLE_VALUE) {
        printf("failed\n");
        return -1;
    }

    do {
        //获取DriverStore里的本名
        DWORD requiredSize = 0;
        SetupGetInfDriverStoreLocation(wfd.cFileName, NULL, NULL, NULL, 0, &requiredSize);

        TCHAR* buffer = new TCHAR[requiredSize];
        if (SetupGetInfDriverStoreLocation(wfd.cFileName, NULL, NULL, buffer, requiredSize, NULL)) {
            //wprintf(L"Driver Store Path: %s\n", buffer);
            TCHAR* infName = (TCHAR*)GetFileNameFromPathW(buffer);

            int result = CompareStringW(
                             LOCALE_USER_DEFAULT,       // 使用当前用户区域设置
                             NORM_IGNORECASE,           // 忽略大小写
                             infName, -1,
                             argv[1], -1
                         );

            if (result == CSTR_EQUAL) {
                wprintf(L"find %s\n", argv[1]);
                //到这里表示，找到了以输入为Original File Name的，Published Name（oem*inf）

                //接下来卸载就行，wfd.cFileName
                TCHAR cmdBuffer[100] = { 0 };
                swprintf(cmdBuffer, 100, L"pnputil /delete-driver %s /uninstall /force", wfd.cFileName);
                _wsystem(cmdBuffer);



            }

            int i = 0;
        }

        delete[] buffer;

    } while (FindNextFile(hFind, &wfd));

    FindClose(hFind);


    return 0;
}