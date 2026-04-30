// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include "HttpClient.h"
#include <commctrl.h>

#pragma comment(lib, "comctl32.lib")

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

HWND g_hUrlEdit = nullptr;
HWND g_hMethodCombo = nullptr;
HWND g_hHeadersEdit = nullptr;
HWND g_hBodyTextRadio = nullptr;
HWND g_hBodyBinaryRadio = nullptr;
HWND g_hBodyEdit = nullptr;
HWND g_hBrowseButton = nullptr;
HWND g_hSendButton = nullptr;
HWND g_hResponseStatus = nullptr;
HWND g_hResponseHeaders = nullptr;
HWND g_hResponseBody = nullptr;

ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

void CreateHttpControls(HWND hWnd);
void OnSendRequest(HWND hWnd);
void OnBrowseFile(HWND hWnd);
void LayoutControls(HWND hWnd);
std::wstring GetWindowTextW(HWND hWnd);
std::map<std::wstring, std::wstring> ParseHeaders(const std::wstring& strHeaders);
std::wstring GetFileExtension(const std::wstring& strFilePath);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icex);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, 1200, 800, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        CreateHttpControls(hWnd);
        break;
    case WM_SIZE:
        LayoutControls(hWnd);
        break;
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);

            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            case IDC_SEND_BUTTON:
                if (wmEvent == BN_CLICKED)
                {
                    OnSendRequest(hWnd);
                }
                break;
            case IDC_BROWSE_BUTTON:
                if (wmEvent == BN_CLICKED)
                {
                    OnBrowseFile(hWnd);
                }
                break;
            case IDC_BODY_TEXT_RADIO:
            case IDC_BODY_BINARY_RADIO:
                if (wmEvent == BN_CLICKED)
                {
                    BOOL bTextChecked = (IsDlgButtonChecked(hWnd, IDC_BODY_TEXT_RADIO) == BST_CHECKED);
                    EnableWindow(g_hBrowseButton, !bTextChecked);
                }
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
            EndPaint(hWnd, &ps);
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

void CreateHttpControls(HWND hWnd)
{
    HFONT hFont = CreateFontW(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"MS Shell Dlg");

    HFONT hFontBold = CreateFontW(12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"MS Shell Dlg");

    CreateWindowExW(0, L"STATIC", L"URL:", WS_VISIBLE | WS_CHILD | SS_LEFT,
        0, 0, 0, 0, hWnd, (HMENU)IDC_URL_LABEL, hInst, nullptr);

    g_hUrlEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"https://www.example.com",
        WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
        0, 0, 0, 0, hWnd, (HMENU)IDC_URL_EDIT, hInst, nullptr);

    CreateWindowExW(0, L"STATIC", L"方法:", WS_VISIBLE | WS_CHILD | SS_LEFT,
        0, 0, 0, 0, hWnd, (HMENU)IDC_METHOD_LABEL, hInst, nullptr);

    g_hMethodCombo = CreateWindowExW(0, L"COMBOBOX", nullptr,
        WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
        0, 0, 0, 200, hWnd, (HMENU)IDC_METHOD_COMBO, hInst, nullptr);

    const WCHAR* pMethods[] = { L"GET", L"POST", L"PUT", L"DELETE", L"HEAD", L"OPTIONS", L"PATCH" };
    for (int i = 0; i < _countof(pMethods); i++)
    {
        SendMessageW(g_hMethodCombo, CB_ADDSTRING, 0, (LPARAM)pMethods[i]);
    }
    SendMessageW(g_hMethodCombo, CB_SETCURSEL, 0, 0);

    CreateWindowExW(0, L"STATIC", L"请求头", WS_VISIBLE | WS_CHILD | SS_LEFT,
        0, 0, 0, 0, hWnd, (HMENU)IDC_HEADERS_GROUP, hInst, nullptr);

    g_hHeadersEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
        L"Content-Type: application/json\r\nUser-Agent: MFC HTTP Client/1.0",
        WS_VISIBLE | WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN,
        0, 0, 0, 0, hWnd, (HMENU)IDC_HEADERS_EDIT, hInst, nullptr);

    CreateWindowExW(0, L"STATIC", L"请求体", WS_VISIBLE | WS_CHILD | SS_LEFT,
        0, 0, 0, 0, hWnd, (HMENU)IDC_BODY_GROUP, hInst, nullptr);

    g_hBodyTextRadio = CreateWindowExW(0, L"BUTTON", L"文本",
        WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON | WS_GROUP,
        0, 0, 0, 0, hWnd, (HMENU)IDC_BODY_TEXT_RADIO, hInst, nullptr);

    g_hBodyBinaryRadio = CreateWindowExW(0, L"BUTTON", L"二进制(文件)",
        WS_VISIBLE | WS_CHILD | BS_AUTORADIOBUTTON,
        0, 0, 0, 0, hWnd, (HMENU)IDC_BODY_BINARY_RADIO, hInst, nullptr);

    CheckDlgButton(hWnd, IDC_BODY_TEXT_RADIO, BST_CHECKED);

    g_hBodyEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
        L"{\"key\": \"value\"}",
        WS_VISIBLE | WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN,
        0, 0, 0, 0, hWnd, (HMENU)IDC_BODY_EDIT, hInst, nullptr);

    g_hBrowseButton = CreateWindowExW(0, L"BUTTON", L"浏览...",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        0, 0, 0, 0, hWnd, (HMENU)IDC_BROWSE_BUTTON, hInst, nullptr);
    EnableWindow(g_hBrowseButton, FALSE);

    g_hSendButton = CreateWindowExW(0, L"BUTTON", L"发送请求",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        0, 0, 0, 0, hWnd, (HMENU)IDC_SEND_BUTTON, hInst, nullptr);

    CreateWindowExW(0, L"STATIC", L"响应", WS_VISIBLE | WS_CHILD | SS_LEFT,
        0, 0, 0, 0, hWnd, (HMENU)IDC_RESPONSE_GROUP, hInst, nullptr);

    CreateWindowExW(0, L"STATIC", L"状态:", WS_VISIBLE | WS_CHILD | SS_LEFT,
        0, 0, 0, 0, hWnd, (HMENU)IDC_STATUS_LABEL, hInst, nullptr);

    g_hResponseStatus = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"等待发送请求...",
        WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | ES_READONLY,
        0, 0, 0, 0, hWnd, (HMENU)IDC_RESPONSE_STATUS, hInst, nullptr);

    CreateWindowExW(0, L"STATIC", L"响应头:", WS_VISIBLE | WS_CHILD | SS_LEFT,
        0, 0, 0, 0, hWnd, (HMENU)IDC_RESPONSE_LABEL, hInst, nullptr);

    g_hResponseHeaders = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_READONLY,
        0, 0, 0, 0, hWnd, (HMENU)IDC_RESPONSE_HEADERS, hInst, nullptr);

    g_hResponseBody = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_READONLY,
        0, 0, 0, 0, hWnd, (HMENU)IDC_RESPONSE_BODY, hInst, nullptr);

    HWND hControls[] = {
        g_hUrlEdit, g_hMethodCombo, g_hHeadersEdit,
        g_hBodyTextRadio, g_hBodyBinaryRadio, g_hBodyEdit,
        g_hBrowseButton, g_hSendButton, g_hResponseStatus,
        g_hResponseHeaders, g_hResponseBody
    };

    for (int i = 0; i < _countof(hControls); i++)
    {
        SendMessageW(hControls[i], WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    HWND hLabels[] = {
        GetDlgItem(hWnd, IDC_HEADERS_GROUP),
        GetDlgItem(hWnd, IDC_BODY_GROUP),
        GetDlgItem(hWnd, IDC_RESPONSE_GROUP)
    };

    for (int i = 0; i < _countof(hLabels); i++)
    {
        SendMessageW(hLabels[i], WM_SETFONT, (WPARAM)hFontBold, TRUE);
    }

    LayoutControls(hWnd);
}

void LayoutControls(HWND hWnd)
{
    RECT rcClient;
    GetClientRect(hWnd, &rcClient);

    int nMargin = 10;
    int nControlHeight = 28;
    int nLabelWidth = 40;
    int nComboWidth = 100;
    int nButtonWidth = 80;

    int nX = nMargin;
    int nY = nMargin;

    SetWindowPos(GetDlgItem(hWnd, IDC_URL_LABEL), nullptr, nX, nY + 5, nLabelWidth, nControlHeight, SWP_NOZORDER);
    nX += nLabelWidth + 5;

    int nUrlWidth = rcClient.right - nX - nComboWidth - 20 - nButtonWidth - nMargin;
    SetWindowPos(g_hUrlEdit, nullptr, nX, nY, nUrlWidth, nControlHeight, SWP_NOZORDER);
    nX += nUrlWidth + 10;

    SetWindowPos(GetDlgItem(hWnd, IDC_METHOD_LABEL), nullptr, nX, nY + 5, 30, nControlHeight, SWP_NOZORDER);
    nX += 30 + 5;

    SetWindowPos(g_hMethodCombo, nullptr, nX, nY, nComboWidth, nControlHeight, SWP_NOZORDER);
    SendMessageW(g_hMethodCombo, CB_SETDROPPEDWIDTH, nComboWidth, 0);
    SendMessageW(g_hMethodCombo, CB_SETDROPPEDHEIGHT, 200, 0);
    nX += nComboWidth + 10;

    SetWindowPos(g_hSendButton, nullptr, nX, nY, nButtonWidth, nControlHeight, SWP_NOZORDER);

    nY += nControlHeight + 15;
    nX = nMargin;

    int nLeftWidth = (rcClient.right - 3 * nMargin) / 2;
    int nRightWidth = nLeftWidth;

    SetWindowPos(GetDlgItem(hWnd, IDC_HEADERS_GROUP), nullptr, nX, nY, nLeftWidth, 20, SWP_NOZORDER);
    nY += 20;

    int nHeadersHeight = 150;
    SetWindowPos(g_hHeadersEdit, nullptr, nX, nY, nLeftWidth, nHeadersHeight, SWP_NOZORDER);
    nY += nHeadersHeight + 15;

    SetWindowPos(GetDlgItem(hWnd, IDC_BODY_GROUP), nullptr, nX, nY, nLeftWidth, 20, SWP_NOZORDER);
    nY += 20;

    int nRadioWidth = 120;
    SetWindowPos(g_hBodyTextRadio, nullptr, nX, nY, nRadioWidth, nControlHeight, SWP_NOZORDER);
    nX += nRadioWidth + 10;

    SetWindowPos(g_hBodyBinaryRadio, nullptr, nX, nY, 140, nControlHeight, SWP_NOZORDER);
    nX = nMargin;
    nY += nControlHeight + 5;

    int nBodyHeight = 120;
    int nEditWidth = nLeftWidth - nButtonWidth - 10;
    SetWindowPos(g_hBodyEdit, nullptr, nX, nY, nEditWidth, nBodyHeight, SWP_NOZORDER);
    nX += nEditWidth + 10;

    SetWindowPos(g_hBrowseButton, nullptr, nX, nY, nButtonWidth, nControlHeight, SWP_NOZORDER);

    nX = nMargin + nLeftWidth + nMargin;
    nY = nMargin + nControlHeight + 15;

    SetWindowPos(GetDlgItem(hWnd, IDC_RESPONSE_GROUP), nullptr, nX, nY, nRightWidth, 20, SWP_NOZORDER);
    nY += 20;

    SetWindowPos(GetDlgItem(hWnd, IDC_STATUS_LABEL), nullptr, nX, nY + 5, 40, nControlHeight, SWP_NOZORDER);
    nX += 40 + 5;

    int nStatusWidth = nRightWidth - 45;
    SetWindowPos(g_hResponseStatus, nullptr, nX, nY, nStatusWidth, nControlHeight, SWP_NOZORDER);
    nX = nMargin + nLeftWidth + nMargin;
    nY += nControlHeight + 10;

    SetWindowPos(GetDlgItem(hWnd, IDC_RESPONSE_LABEL), nullptr, nX, nY, 60, nControlHeight, SWP_NOZORDER);
    nY += nControlHeight + 5;

    int nResponseTop = nY;
    int nResponseBottom = rcClient.bottom - nMargin;
    int nResponseHeight = (nResponseBottom - nResponseTop - nMargin) / 2;

    SetWindowPos(g_hResponseHeaders, nullptr, nX, nY, nRightWidth, nResponseHeight, SWP_NOZORDER);
    nY += nResponseHeight + nMargin;

    SetWindowPos(g_hResponseBody, nullptr, nX, nY, nRightWidth, nResponseHeight, SWP_NOZORDER);
}

std::wstring GetWindowTextW(HWND hWnd)
{
    int nLength = GetWindowTextLengthW(hWnd);
    if (nLength == 0)
    {
        return L"";
    }

    std::vector<WCHAR> vecBuffer(nLength + 1);
    GetWindowTextW(hWnd, vecBuffer.data(), nLength + 1);

    return vecBuffer.data();
}

std::map<std::wstring, std::wstring> ParseHeaders(const std::wstring& strHeaders)
{
    std::map<std::wstring, std::wstring> mapHeaders;
    size_t pos = 0;

    while (pos < strHeaders.length())
    {
        size_t endPos = strHeaders.find(L"\r\n", pos);
        if (endPos == std::wstring::npos)
        {
            endPos = strHeaders.length();
        }

        std::wstring strLine = strHeaders.substr(pos, endPos - pos);
        pos = (endPos + 2 <= strHeaders.length()) ? endPos + 2 : strHeaders.length();

        if (strLine.empty())
        {
            continue;
        }

        size_t colonPos = strLine.find(L':');
        if (colonPos != std::wstring::npos)
        {
            std::wstring strName = strLine.substr(0, colonPos);
            std::wstring strValue;

            if (colonPos + 1 < strLine.length())
            {
                size_t firstNonSpace = strLine.find_first_not_of(L" \t", colonPos + 1);
                if (firstNonSpace != std::wstring::npos)
                {
                    strValue = strLine.substr(firstNonSpace);
                }
            }

            mapHeaders[strName] = strValue;
        }
    }

    return mapHeaders;
}

std::wstring GetFileExtension(const std::wstring& strFilePath)
{
    size_t dotPos = strFilePath.find_last_of(L'.');
    if (dotPos != std::wstring::npos)
    {
        return strFilePath.substr(dotPos);
    }
    return L"";
}

void OnBrowseFile(HWND hWnd)
{
    OPENFILENAMEW ofn = {0};
    WCHAR szFilePath[MAX_PATH * 2] = {0};

    ofn.lStructSize = sizeof(OPENFILENAMEW);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFilePath;
    ofn.nMaxFile = _countof(szFilePath);
    ofn.lpstrFilter = L"所有文件\0*.*\0文本文件\0*.txt\0JSON文件\0*.json\0\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

    if (GetOpenFileNameW(&ofn))
    {
        SetWindowTextW(g_hBodyEdit, szFilePath);
    }
}

void OnSendRequest(HWND hWnd)
{
    std::wstring strUrl = GetWindowTextW(g_hUrlEdit);
    if (strUrl.empty())
    {
        SetWindowTextW(g_hResponseStatus, L"错误: URL不能为空");
        return;
    }

    WCHAR szMethod[256] = {0};
    int nCurSel = (int)SendMessageW(g_hMethodCombo, CB_GETCURSEL, 0, 0);
    if (nCurSel != CB_ERR)
    {
        SendMessageW(g_hMethodCombo, CB_GETLBTEXT, nCurSel, (LPARAM)szMethod);
    }

    std::wstring strMethod = szMethod;
    std::wstring strHeadersText = GetWindowTextW(g_hHeadersEdit);
    std::map<std::wstring, std::wstring> mapHeaders = ParseHeaders(strHeadersText);

    std::vector<BYTE> vecBody;
    BOOL bBodyBinary = (IsDlgButtonChecked(hWnd, IDC_BODY_BINARY_RADIO) == BST_CHECKED);

    if (bBodyBinary)
    {
        std::wstring strFilePath = GetWindowTextW(g_hBodyEdit);
        if (!strFilePath.empty())
        {
            HANDLE hFile = CreateFileW(strFilePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

            if (hFile != INVALID_HANDLE_VALUE)
            {
                DWORD dwFileSize = GetFileSize(hFile, nullptr);
                if (dwFileSize != INVALID_FILE_SIZE && dwFileSize > 0)
                {
                    vecBody.resize(dwFileSize);
                    DWORD dwBytesRead = 0;
                    if (!ReadFile(hFile, vecBody.data(), dwFileSize, &dwBytesRead, nullptr))
                    {
                        vecBody.clear();
                    }
                }
                CloseHandle(hFile);
            }

            if (mapHeaders.find(L"Content-Type") == mapHeaders.end())
            {
                std::wstring strExt = GetFileExtension(strFilePath);
                std::wstring strContentType = L"application/octet-stream";

                if (strExt == L".txt" || strExt == L".csv")
                {
                    strContentType = L"text/plain";
                }
                else if (strExt == L".json")
                {
                    strContentType = L"application/json";
                }
                else if (strExt == L".xml")
                {
                    strContentType = L"application/xml";
                }
                else if (strExt == L".html" || strExt == L".htm")
                {
                    strContentType = L"text/html";
                }
                else if (strExt == L".jpg" || strExt == L".jpeg")
                {
                    strContentType = L"image/jpeg";
                }
                else if (strExt == L".png")
                {
                    strContentType = L"image/png";
                }
                else if (strExt == L".gif")
                {
                    strContentType = L"image/gif";
                }
                else if (strExt == L".pdf")
                {
                    strContentType = L"application/pdf";
                }
                else if (strExt == L".zip")
                {
                    strContentType = L"application/zip";
                }

                mapHeaders[L"Content-Type"] = strContentType;
            }
        }
    }
    else
    {
        std::wstring strBodyText = GetWindowTextW(g_hBodyEdit);
        if (!strBodyText.empty())
        {
            std::string strUtf8 = CHttpClient::WideToUtf8(strBodyText);
            vecBody.assign(strUtf8.begin(), strUtf8.end());
        }
    }

    SetWindowTextW(g_hResponseStatus, L"正在发送请求...");
    SetWindowTextW(g_hResponseHeaders, L"");
    SetWindowTextW(g_hResponseBody, L"");

    CHttpClient httpClient;
    CHttpClient::HttpResponse response;

    HRESULT hr = httpClient.SendRequest(strUrl, strMethod, mapHeaders, vecBody, response);

    if (FAILED(hr))
    {
        std::wstring strStatus = L"请求失败: " + response.strError;
        SetWindowTextW(g_hResponseStatus, strStatus.c_str());
        return;
    }

    std::wstring strStatus = L"状态码: " + std::to_wstring(response.dwStatusCode);
    if (!response.strStatusText.empty())
    {
        strStatus += L" (" + response.strStatusText + L")";
    }
    SetWindowTextW(g_hResponseStatus, strStatus.c_str());

    std::wstring strResponseHeaders;
    for (const auto& pair : response.mapHeaders)
    {
        strResponseHeaders += pair.first + L": " + pair.second + L"\r\n";
    }
    SetWindowTextW(g_hResponseHeaders, strResponseHeaders.c_str());

    if (!response.vecBody.empty())
    {
        std::wstring strContentType;
        auto it = response.mapHeaders.find(L"Content-Type");
        if (it != response.mapHeaders.end())
        {
            strContentType = it->second;
        }

        BOOL bIsText = FALSE;
        if (strContentType.find(L"text/") != std::wstring::npos ||
            strContentType.find(L"application/json") != std::wstring::npos ||
            strContentType.find(L"application/xml") != std::wstring::npos ||
            strContentType.find(L"application/javascript") != std::wstring::npos ||
            strContentType.empty())
        {
            bIsText = TRUE;
        }

        if (bIsText)
        {
            std::string strBody(response.vecBody.begin(), response.vecBody.end());
            std::wstring strBodyWide = CHttpClient::Utf8ToWide(strBody);

            if (strBodyWide.empty() && !strBody.empty())
            {
                strBodyWide = CHttpClient::AnsiToWide(strBody);
            }

            SetWindowTextW(g_hResponseBody, strBodyWide.c_str());
        }
        else
        {
            std::wstring strBodyInfo = L"[二进制数据]\r\n";
            strBodyInfo += L"内容类型: " + strContentType + L"\r\n";
            strBodyInfo += L"数据大小: " + std::to_wstring(response.vecBody.size()) + L" 字节\r\n";
            strBodyInfo += L"\r\n注意: 这是二进制响应数据，无法以文本形式显示。";

            SetWindowTextW(g_hResponseBody, strBodyInfo.c_str());
        }
    }
    else
    {
        SetWindowTextW(g_hResponseBody, L"[无响应数据]");
    }
}
