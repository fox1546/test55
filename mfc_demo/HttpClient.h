#pragma once
#include <windows.h>
#include <wininet.h>
#include <string>
#include <vector>
#include <map>

#pragma comment(lib, "wininet.lib")

class CHttpClient
{
public:
    struct HttpResponse
    {
        DWORD dwStatusCode;
        std::wstring strStatusText;
        std::map<std::wstring, std::wstring> mapHeaders;
        std::vector<BYTE> vecBody;
        std::wstring strError;
    };

    CHttpClient();
    ~CHttpClient();

    HRESULT SendRequest(
        const std::wstring& strUrl,
        const std::wstring& strMethod,
        const std::map<std::wstring, std::wstring>& mapHeaders,
        const std::vector<BYTE>& vecBody,
        HttpResponse& response);

    static std::wstring AnsiToWide(const std::string& strAnsi);
    static std::string WideToAnsi(const std::wstring& strWide);
    static std::wstring Utf8ToWide(const std::string& strUtf8);
    static std::string WideToUtf8(const std::wstring& strWide);

private:
    HINTERNET m_hSession;

    HRESULT ParseUrl(
        const std::wstring& strUrl,
        std::wstring& strHost,
        std::wstring& strPath,
        INTERNET_PORT& nPort,
        BOOL& bSecure);

    HRESULT AddRequestHeaders(
        HINTERNET hRequest,
        const std::map<std::wstring, std::wstring>& mapHeaders);

    HRESULT GetResponseHeaders(
        HINTERNET hRequest,
        std::map<std::wstring, std::wstring>& mapHeaders);

    HRESULT GetResponseBody(
        HINTERNET hRequest,
        std::vector<BYTE>& vecBody);
};
