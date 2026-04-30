#include "framework.h"
#include "HttpClient.h"
#include <sstream>

CHttpClient::CHttpClient()
    : m_hSession(nullptr)
{
    m_hSession = InternetOpenW(
        L"MFC HTTP Client/1.0",
        INTERNET_OPEN_TYPE_PRECONFIG,
        nullptr,
        nullptr,
        0);
}

CHttpClient::~CHttpClient()
{
    if (m_hSession)
    {
        InternetCloseHandle(m_hSession);
        m_hSession = nullptr;
    }
}

HRESULT CHttpClient::SendRequest(
    const std::wstring& strUrl,
    const std::wstring& strMethod,
    const std::map<std::wstring, std::wstring>& mapHeaders,
    const std::vector<BYTE>& vecBody,
    HttpResponse& response)
{
    response.dwStatusCode = 0;
    response.strStatusText.clear();
    response.mapHeaders.clear();
    response.vecBody.clear();
    response.strError.clear();

    if (!m_hSession)
    {
        response.strError = L"InternetOpen failed";
        return E_FAIL;
    }

    std::wstring strHost, strPath;
    INTERNET_PORT nPort = INTERNET_DEFAULT_HTTP_PORT;
    BOOL bSecure = FALSE;

    HRESULT hr = ParseUrl(strUrl, strHost, strPath, nPort, bSecure);
    if (FAILED(hr))
    {
        response.strError = L"Invalid URL: " + strUrl;
        return hr;
    }

    HINTERNET hConnect = InternetConnectW(
        m_hSession,
        strHost.c_str(),
        nPort,
        nullptr,
        nullptr,
        INTERNET_SERVICE_HTTP,
        0,
        0);

    if (!hConnect)
    {
        DWORD dwError = GetLastError();
        response.strError = L"InternetConnect failed. Error: " + std::to_wstring(dwError);
        return E_FAIL;
    }

    DWORD dwFlags = INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE;
    if (bSecure)
    {
        dwFlags |= INTERNET_FLAG_SECURE;
        dwFlags |= INTERNET_FLAG_IGNORE_CERT_CN_INVALID;
        dwFlags |= INTERNET_FLAG_IGNORE_CERT_DATE_INVALID;
    }

    HINTERNET hRequest = HttpOpenRequestW(
        hConnect,
        strMethod.c_str(),
        strPath.c_str(),
        nullptr,
        nullptr,
        nullptr,
        dwFlags,
        0);

    if (!hRequest)
    {
        DWORD dwError = GetLastError();
        response.strError = L"HttpOpenRequest failed. Error: " + std::to_wstring(dwError);
        InternetCloseHandle(hConnect);
        return E_FAIL;
    }

    hr = AddRequestHeaders(hRequest, mapHeaders);
    if (FAILED(hr))
    {
        response.strError = L"AddRequestHeaders failed";
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        return hr;
    }

    LPCVOID lpBody = nullptr;
    DWORD dwBodyLength = 0;
    if (!vecBody.empty())
    {
        lpBody = vecBody.data();
        dwBodyLength = static_cast<DWORD>(vecBody.size());
    }

    BOOL bResult = HttpSendRequestW(
        hRequest,
        nullptr,
        0,
        const_cast<LPVOID>(lpBody),
        dwBodyLength);

    if (!bResult)
    {
        DWORD dwError = GetLastError();
        response.strError = L"HttpSendRequest failed. Error: " + std::to_wstring(dwError);
        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        return E_FAIL;
    }

    DWORD dwStatusCode = 0;
    DWORD dwBufferSize = sizeof(dwStatusCode);
    DWORD dwIndex = 0;

    bResult = HttpQueryInfoW(
        hRequest,
        HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER,
        &dwStatusCode,
        &dwBufferSize,
        &dwIndex);

    if (bResult)
    {
        response.dwStatusCode = dwStatusCode;
    }

    WCHAR szStatusText[256] = {0};
    dwBufferSize = sizeof(szStatusText);
    dwIndex = 0;

    bResult = HttpQueryInfoW(
        hRequest,
        HTTP_QUERY_STATUS_TEXT,
        szStatusText,
        &dwBufferSize,
        &dwIndex);

    if (bResult)
    {
        response.strStatusText = szStatusText;
    }

    hr = GetResponseHeaders(hRequest, response.mapHeaders);
    if (FAILED(hr))
    {
    }

    hr = GetResponseBody(hRequest, response.vecBody);
    if (FAILED(hr))
    {
    }

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);

    return S_OK;
}

HRESULT CHttpClient::ParseUrl(
    const std::wstring& strUrl,
    std::wstring& strHost,
    std::wstring& strPath,
    INTERNET_PORT& nPort,
    BOOL& bSecure)
{
    URL_COMPONENTSW urlComponents = {0};
    urlComponents.dwStructSize = sizeof(urlComponents);

    urlComponents.dwHostNameLength = 1;
    urlComponents.dwUrlPathLength = 1;
    urlComponents.dwExtraInfoLength = 1;

    if (!InternetCrackUrlW(strUrl.c_str(), static_cast<DWORD>(strUrl.length()), 0, &urlComponents))
    {
        return E_INVALIDARG;
    }

    if (urlComponents.lpszHostName && urlComponents.dwHostNameLength > 0)
    {
        strHost = std::wstring(urlComponents.lpszHostName, urlComponents.dwHostNameLength);
    }
    else
    {
        return E_INVALIDARG;
    }

    if (urlComponents.lpszUrlPath && urlComponents.dwUrlPathLength > 0)
    {
        strPath = std::wstring(urlComponents.lpszUrlPath, urlComponents.dwUrlPathLength);
    }
    else
    {
        strPath = L"/";
    }

    if (urlComponents.lpszExtraInfo && urlComponents.dwExtraInfoLength > 0)
    {
        strPath += std::wstring(urlComponents.lpszExtraInfo, urlComponents.dwExtraInfoLength);
    }

    nPort = urlComponents.nPort;
    bSecure = (urlComponents.nScheme == INTERNET_SCHEME_HTTPS);

    return S_OK;
}

HRESULT CHttpClient::AddRequestHeaders(
    HINTERNET hRequest,
    const std::map<std::wstring, std::wstring>& mapHeaders)
{
    for (const auto& pair : mapHeaders)
    {
        std::wstring strHeader = pair.first + L": " + pair.second + L"\r\n";

        BOOL bResult = HttpAddRequestHeadersW(
            hRequest,
            strHeader.c_str(),
            static_cast<DWORD>(strHeader.length()),
            HTTP_ADDREQ_FLAG_ADD | HTTP_ADDREQ_FLAG_REPLACE);

        if (!bResult)
        {
            return E_FAIL;
        }
    }

    return S_OK;
}

HRESULT CHttpClient::GetResponseHeaders(
    HINTERNET hRequest,
    std::map<std::wstring, std::wstring>& mapHeaders)
{
    DWORD dwBufferSize = 0;
    DWORD dwIndex = 0;

    BOOL bResult = HttpQueryInfoW(
        hRequest,
        HTTP_QUERY_RAW_HEADERS_CRLF,
        nullptr,
        &dwBufferSize,
        &dwIndex);

    if (!bResult && GetLastError() != ERROR_INSUFFICIENT_BUFFER)
    {
        return E_FAIL;
    }

    std::vector<WCHAR> vecBuffer(dwBufferSize / sizeof(WCHAR) + 1, 0);

    dwIndex = 0;
    bResult = HttpQueryInfoW(
        hRequest,
        HTTP_QUERY_RAW_HEADERS_CRLF,
        vecBuffer.data(),
        &dwBufferSize,
        &dwIndex);

    if (!bResult)
    {
        return E_FAIL;
    }

    std::wstring strHeaders(vecBuffer.data());
    size_t pos = 0;

    while (pos < strHeaders.length())
    {
        size_t endPos = strHeaders.find(L"\r\n", pos);
        if (endPos == std::wstring::npos)
        {
            break;
        }

        std::wstring strLine = strHeaders.substr(pos, endPos - pos);
        pos = endPos + 2;

        size_t colonPos = strLine.find(L':');
        if (colonPos != std::wstring::npos)
        {
            std::wstring strName = strLine.substr(0, colonPos);
            std::wstring strValue = strLine.substr(colonPos + 1);

            size_t firstNonSpace = strValue.find_first_not_of(L" \t");
            if (firstNonSpace != std::wstring::npos)
            {
                strValue = strValue.substr(firstNonSpace);
            }

            mapHeaders[strName] = strValue;
        }
    }

    return S_OK;
}

HRESULT CHttpClient::GetResponseBody(
    HINTERNET hRequest,
    std::vector<BYTE>& vecBody)
{
    const DWORD BUFFER_SIZE = 4096;
    BYTE szBuffer[BUFFER_SIZE];
    DWORD dwBytesRead = 0;

    vecBody.clear();

    while (InternetReadFile(hRequest, szBuffer, BUFFER_SIZE, &dwBytesRead) && dwBytesRead > 0)
    {
        vecBody.insert(vecBody.end(), szBuffer, szBuffer + dwBytesRead);
    }

    return S_OK;
}

std::wstring CHttpClient::AnsiToWide(const std::string& strAnsi)
{
    if (strAnsi.empty())
    {
        return L"";
    }

    int nSize = MultiByteToWideChar(CP_ACP, 0, strAnsi.c_str(), -1, nullptr, 0);
    if (nSize <= 0)
    {
        return L"";
    }

    std::vector<WCHAR> vecBuffer(nSize);
    MultiByteToWideChar(CP_ACP, 0, strAnsi.c_str(), -1, vecBuffer.data(), nSize);

    return vecBuffer.data();
}

std::string CHttpClient::WideToAnsi(const std::wstring& strWide)
{
    if (strWide.empty())
    {
        return "";
    }

    int nSize = WideCharToMultiByte(CP_ACP, 0, strWide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (nSize <= 0)
    {
        return "";
    }

    std::vector<char> vecBuffer(nSize);
    WideCharToMultiByte(CP_ACP, 0, strWide.c_str(), -1, vecBuffer.data(), nSize, nullptr, nullptr);

    return vecBuffer.data();
}

std::wstring CHttpClient::Utf8ToWide(const std::string& strUtf8)
{
    if (strUtf8.empty())
    {
        return L"";
    }

    int nSize = MultiByteToWideChar(CP_UTF8, 0, strUtf8.c_str(), -1, nullptr, 0);
    if (nSize <= 0)
    {
        return L"";
    }

    std::vector<WCHAR> vecBuffer(nSize);
    MultiByteToWideChar(CP_UTF8, 0, strUtf8.c_str(), -1, vecBuffer.data(), nSize);

    return vecBuffer.data();
}

std::string CHttpClient::WideToUtf8(const std::wstring& strWide)
{
    if (strWide.empty())
    {
        return "";
    }

    int nSize = WideCharToMultiByte(CP_UTF8, 0, strWide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (nSize <= 0)
    {
        return "";
    }

    std::vector<char> vecBuffer(nSize);
    WideCharToMultiByte(CP_UTF8, 0, strWide.c_str(), -1, vecBuffer.data(), nSize, nullptr, nullptr);

    return vecBuffer.data();
}
