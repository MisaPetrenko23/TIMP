#include "pch.h"
#include "DatabaseManager.h"

#include <algorithm>
#include <filesystem>
#include <cstring>
#include <wincrypt.h>

#pragma comment(lib, "Advapi32.lib")

namespace
{
    std::string HashHex(const std::string& data, ALG_ID algorithm)
    {
        std::string result;
        HCRYPTPROV prov = 0;
        HCRYPTHASH hash = 0;

        if (!::CryptAcquireContextW(&prov, nullptr, nullptr,
                                    PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
            return result;

        if (!::CryptCreateHash(prov, algorithm, 0, 0, &hash))
        {
            ::CryptReleaseContext(prov, 0);
            return result;
        }

        if (data.empty() ||
            ::CryptHashData(hash,
                            reinterpret_cast<const BYTE*>(data.data()),
                            static_cast<DWORD>(data.size()), 0))
        {
            BYTE digest[32]{};
            DWORD digestLen = sizeof(digest);
            if (::CryptGetHashParam(hash, HP_HASHVAL, digest, &digestLen, 0))
            {
                static const char* hex = "0123456789abcdef";
                result.reserve(digestLen * 2);
                for (DWORD i = 0; i < digestLen; ++i)
                {
                    result += hex[digest[i] >> 4];
                    result += hex[digest[i] & 0x0F];
                }
            }
        }

        if (hash) ::CryptDestroyHash(hash);
        ::CryptReleaseContext(prov, 0);
        return result;
    }
}

std::string DatabaseManager::Sha256Hex(const std::string& data)
{
    return HashHex(data, CALG_SHA_256);
}

std::string DatabaseManager::Md5Hex(const std::string& data)
{
    return HashHex(data, CALG_MD5);
}

void DatabaseManager::PrepareEnvironment()
{
    wchar_t exePath[MAX_PATH]{};
    const DWORD len = ::GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return;

    const std::filesystem::path exeDir =
        std::filesystem::path(exePath).parent_path();
    const std::filesystem::path fbDir = exeDir / L"firebird";
    std::error_code ec;

    if (std::filesystem::exists(fbDir / L"plugins" / L"engine12.dll", ec))
        ::SetEnvironmentVariableW(L"FIREBIRD", fbDir.c_str());
}

std::string DatabaseManager::FindDatabaseFile()
{
    wchar_t exePath[MAX_PATH]{};
    const DWORD len = ::GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return {};

    std::filesystem::path exeDir = std::filesystem::path(exePath).parent_path();
    const wchar_t* dbName = L"CAESARCIPHERDB.FDB";

    std::vector<std::filesystem::path> candidates{
        exeDir / dbName,
        exeDir.parent_path() / dbName,
        exeDir.parent_path().parent_path() / dbName,
        exeDir.parent_path() / L"MFCApplication1" / dbName,
        exeDir.parent_path().parent_path() / L"MFCApplication1" / L"x64" / L"Debug" / dbName,
        exeDir.parent_path().parent_path() / L"x64" / L"Debug" / dbName,
    };

    for (const auto& p : candidates)
    {
        std::error_code ec;
        if (std::filesystem::exists(p, ec))
        {
            const auto u8 = std::filesystem::absolute(p, ec).u8string();
            return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
        }
    }
    return {};
}

std::string DatabaseManager::FindRedDatabaseIsql()
{
    const std::filesystem::path p =
        L"C:\\Program Files\\RedDatabase\\isql.exe";
    std::error_code ec;
    if (std::filesystem::exists(p, ec))
    {
        const auto u8 = p.u8string();
        return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
    }
    return {};
}

bool DatabaseManager::Connect(const std::string& dbPath, std::string& error)
{
    PrepareEnvironment();
    return m_db.Connect(dbPath, "SYSDBA", "masterkey", error);
}

bool DatabaseManager::Authenticate(const std::string& username,
                                   const std::string& password,
                                   int& userId,
                                   std::string& error)
{
    if (!m_db.IsConnected())
    {
        error = "БД не подключена";
        return false;
    }

    const std::string hash = Sha256Hex(password);
    return m_db.QueryInt(
        "SELECT FIRST 1 ID FROM USERS "
        "WHERE USERNAME = ? AND PASSWORDHASH = ?",
        { username, hash }, userId, error);
}

bool DatabaseManager::GetFirstUserId(int& userId, std::string& error)
{
    return m_db.QueryInt(
        "SELECT FIRST 1 ID FROM USERS ORDER BY ID", {}, userId, error);
}

bool DatabaseManager::RegisterFile(int userId,
                                   const std::string& fileName,
                                   int fileSize,
                                   const std::string& fileHash,
                                   int& fileId,
                                   std::string& error)
{
    return m_db.QueryInt(
        "SELECT OUT_ID FROM SP_REGISTER_FILE(?, ?, ?, ?)",
        { userId, fileName, fileSize, fileHash }, fileId, error);
}

bool DatabaseManager::LogOperation(int fileId,
                                   const std::string& operationType,
                                   int shift,
                                   int& operationId,
                                   std::string& error)
{
    return m_db.QueryInt(
        "SELECT OUT_ID FROM SP_LOG_OPERATION(?, ?, ?)",
        { fileId, operationType, shift }, operationId, error);
}

bool DatabaseManager::AddCrackAnalysis(int operationId,
                                       int foundShift,
                                       double fitnessScore,
                                       int textLength,
                                       int& analysisId,
                                       std::string& error)
{
    return m_db.QueryInt(
        "SELECT OUT_ID FROM SP_ADD_CRACK_ANALYSIS(?, ?, ?, ?)",
        { operationId, foundShift, fitnessScore, textLength },
        analysisId, error);
}

bool DatabaseManager::GetHistory(std::vector<HistoryRow>& rows,
                                 std::string& error)
{
    std::vector<std::vector<std::string>> raw;
    if (!m_db.QueryRows("SELECT * FROM SP_GET_OPERATION_HISTORY", raw, error))
        return false;

    rows.clear();
    rows.reserve(raw.size());

    for (const auto& r : raw)
    {
        if (r.size() < 8) continue;
        rows.push_back({ r[0], r[1], r[2], r[3],
                         r[4], r[5], r[6], r[7] });
    }
    return true;
}
