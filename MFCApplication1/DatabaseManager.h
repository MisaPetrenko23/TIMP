#pragma once

#include "FirebirdDb.h"

#include <string>
#include <vector>

// Высокоуровневая обёртка над FirebirdDb.
// Диалог работает только с этим классом и не содержит SQL или GEN_ID.
class DatabaseManager
{
public:
    struct HistoryRow
    {
        std::string id;
        std::string user;
        std::string file;
        std::string operation;
        std::string shift;
        std::string date;
        std::string found;
        std::string fitness;
    };

    // Хэши для тестовых данных и проверки пароля при авторизации.
    static std::string Sha256Hex(const std::string& data);
    static std::string Md5Hex(const std::string& data);

    // Подготовка окружения и поиск файла БД рядом с exe.
    static void PrepareEnvironment();
    static std::string FindDatabaseFile();
    static std::string FindRedDatabaseIsql();

    bool Connect(const std::string& dbPath, std::string& error);
    bool IsConnected() const { return m_db.IsConnected(); }

    // Проверка логина и пароля (пароль хэшируется в SHA-256).
    bool Authenticate(const std::string& username,
                      const std::string& password,
                      int& userId,
                      std::string& error);

    bool GetFirstUserId(int& userId, std::string& error);

    // Все операции записи идут через хранимые процедуры.
    bool RegisterFile(int userId,
                      const std::string& fileName,
                      int fileSize,
                      const std::string& fileHash,
                      int& fileId,
                      std::string& error);

    bool LogOperation(int fileId,
                      const std::string& operationType,
                      int shift,
                      int& operationId,
                      std::string& error);

    bool AddCrackAnalysis(int operationId,
                          int foundShift,
                          double fitnessScore,
                          int textLength,
                          int& analysisId,
                          std::string& error);

    bool GetHistory(std::vector<HistoryRow>& rows, std::string& error);

private:
    FirebirdDb m_db;
};
