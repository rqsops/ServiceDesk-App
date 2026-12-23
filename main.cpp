#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>

#include <algorithm>
#include <cstdint>
#include <ctime>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "sqlite3.h"

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

enum Role {
    ROLE_REQUESTER = 1,
    ROLE_EXECUTOR = 2,
    ROLE_ADMIN = 3
};

enum TicketStatus {
    STATUS_NEW = 1,
    STATUS_IN_PROGRESS = 2,
    STATUS_ON_REVIEW = 3,
    STATUS_CLOSED = 4,
    STATUS_REJECTED = 5
};

enum Priority {
    PRIORITY_LOW = 1,
    PRIORITY_MEDIUM = 2,
    PRIORITY_HIGH = 3,
    PRIORITY_CRITICAL = 4
};

enum TicketFilter {
    FILTER_ALL = 0,
    FILTER_NEW = 1,
    FILTER_IN_PROGRESS = 2,
    FILTER_ON_REVIEW = 3,
    FILTER_CLOSED = 4,
    FILTER_REJECTED = 5,
    FILTER_ASSIGNED_TO_ME = 6
};

struct User {
    int id = 0;
    std::wstring login;
    std::wstring full_name;
    std::wstring email;
    int role = 0;
};

struct Category {
    int id = 0;
    std::wstring name;
};

struct Ticket {
    int id = 0;
    std::wstring title;
    std::wstring description;
    int category_id = 0;
    std::wstring category_name;
    int priority = 0;
    int status = 0;
    int author_id = 0;
    std::wstring author_name;
    std::wstring author_email;
    int assignee_id = 0;
    std::wstring assignee_name;
    std::wstring assignee_email;
    std::wstring created_at;
    std::wstring updated_at;
};

struct Attachment {
    int id = 0;
    int ticket_id = 0;
    std::wstring original_name;
    std::wstring stored_name;
    long long file_size = 0;
    std::wstring uploaded_by_name;
    std::wstring uploaded_at;
};

struct HistoryItem {
    int id = 0;
    std::wstring user_name;
    std::wstring action;
    std::wstring details;
    std::wstring changed_at;
};

struct LogItem {
    int id = 0;
    std::wstring user_name;
    std::wstring action;
    std::wstring details;
    std::wstring created_at;
};

struct Result {
    bool ok = false;
    std::wstring message;
};

struct TabDef {
    const wchar_t* title;
    int filter;
};

std::string toUtf8(const std::wstring& text) {
    if (text.empty()) {
        return "";
    }
    int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], size, nullptr, nullptr);
    return result;
}

std::wstring fromUtf8(const std::string& text) {
    if (text.empty()) {
        return L"";
    }
    int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], size);
    return result;
}

std::wstring trimW(const std::wstring& text) {
    size_t begin = 0;
    while (begin < text.size() && std::iswspace(text[begin])) {
        ++begin;
    }
    size_t end = text.size();
    while (end > begin && std::iswspace(text[end - 1])) {
        --end;
    }
    return text.substr(begin, end - begin);
}

std::wstring toLowerAsciiW(std::wstring text) {
    for (wchar_t& c : text) {
        if (c >= L'A' && c <= L'Z') {
            c = static_cast<wchar_t>(c - L'A' + L'a');
        }
    }
    return text;
}

std::wstring nowString(const wchar_t* format = L"%Y-%m-%d %H:%M:%S") {
    std::time_t current = std::time(nullptr);
    std::tm* local = std::localtime(&current);
    std::wostringstream out;
    if (local != nullptr) {
        out << std::put_time(local, format);
    }
    return out.str();
}

std::wstring formatBytes(long long bytes) {
    if (bytes < 1024) {
        return std::to_wstring(bytes) + L" Б";
    }
    std::wostringstream out;
    out << std::fixed << std::setprecision(1);
    if (bytes < 1024LL * 1024LL) {
        out << (static_cast<double>(bytes) / 1024.0) << L" КБ";
    } else {
        out << (static_cast<double>(bytes) / (1024.0 * 1024.0)) << L" МБ";
    }
    return out.str();
}

std::wstring roleName(int role) {
    switch (role) {
        case ROLE_REQUESTER: return L"Заявитель";
        case ROLE_EXECUTOR: return L"Исполнитель";
        case ROLE_ADMIN: return L"Администратор";
        default: return L"Неизвестная роль";
    }
}

std::wstring statusName(int status) {
    switch (status) {
        case STATUS_NEW: return L"Новая";
        case STATUS_IN_PROGRESS: return L"В работе";
        case STATUS_ON_REVIEW: return L"На проверке";
        case STATUS_CLOSED: return L"Закрыта";
        case STATUS_REJECTED: return L"Отклонена";
        default: return L"Неизвестный статус";
    }
}

std::wstring priorityName(int priority) {
    switch (priority) {
        case PRIORITY_LOW: return L"Низкий";
        case PRIORITY_MEDIUM: return L"Средний";
        case PRIORITY_HIGH: return L"Высокий";
        case PRIORITY_CRITICAL: return L"Критический";
        default: return L"Неизвестный приоритет";
    }
}

bool isTerminalStatus(int status) {
    return status == STATUS_CLOSED || status == STATUS_REJECTED;
}

// жёстко зашитый жизненный цикл: из "Новой" сразу в "Закрыта" не получится
bool isTransitionAllowed(int from, int to) {
    if (from == STATUS_NEW) {
        return to == STATUS_IN_PROGRESS || to == STATUS_REJECTED;
    }
    if (from == STATUS_IN_PROGRESS) {
        return to == STATUS_ON_REVIEW || to == STATUS_REJECTED;
    }
    if (from == STATUS_ON_REVIEW) {
        return to == STATUS_CLOSED || to == STATUS_IN_PROGRESS || to == STATUS_REJECTED;
    }
    return false;
}

bool canViewTicket(const User& user, const Ticket& ticket) {
    if (user.role == ROLE_ADMIN || user.role == ROLE_EXECUTOR) {
        return true;
    }
    return ticket.author_id == user.id;
}

bool canEditTicket(const User& user, const Ticket& ticket) {
    if (isTerminalStatus(ticket.status)) {
        return false;
    }
    if (user.role == ROLE_ADMIN) {
        return true;
    }
    if (user.role == ROLE_EXECUTOR) {
        return ticket.assignee_id == user.id;
    }
    return ticket.author_id == user.id && ticket.status == STATUS_NEW;
}

// проверяем не только сам переход, но и то, кому он разрешён
bool canChangeTicketStatus(const User& user, const Ticket& ticket, int target) {
    if (!isTransitionAllowed(ticket.status, target)) {
        return false;
    }
    if (target == STATUS_REJECTED) {
        return user.role == ROLE_ADMIN || user.role == ROLE_EXECUTOR;
    }
    if (ticket.status == STATUS_NEW && target == STATUS_IN_PROGRESS) {
        if (user.role == ROLE_ADMIN) {
            return ticket.assignee_id != 0;
        }
        return user.role == ROLE_EXECUTOR && (ticket.assignee_id == 0 || ticket.assignee_id == user.id);
    }
    if (ticket.status == STATUS_IN_PROGRESS && target == STATUS_ON_REVIEW) {
        return user.role == ROLE_ADMIN || (user.role == ROLE_EXECUTOR && ticket.assignee_id == user.id);
    }
    if (ticket.status == STATUS_ON_REVIEW && target == STATUS_CLOSED) {
        return user.role == ROLE_ADMIN || ticket.author_id == user.id;
    }
    if (ticket.status == STATUS_ON_REVIEW && target == STATUS_IN_PROGRESS) {
        return user.role == ROLE_ADMIN || ticket.author_id == user.id;
    }
    return false;
}

std::wstring transitionDeniedReason(const User& user, const Ticket& ticket, int target) {
    if (!isTransitionAllowed(ticket.status, target)) {
        return L"Переход «" + statusName(ticket.status) + L" -> " + statusName(target) +
               L"» запрещён жизненным циклом заявки";
    }
    if (target == STATUS_REJECTED) {
        return L"Отклонить заявку может исполнитель или администратор";
    }
    if (ticket.status == STATUS_NEW && target == STATUS_IN_PROGRESS) {
        if (user.role == ROLE_ADMIN) {
            return L"Сначала назначьте исполнителя на заявку";
        }
        return L"Взять заявку в работу может исполнитель (свободную или назначенную на него) или администратор после назначения исполнителя";
    }
    if (ticket.status == STATUS_IN_PROGRESS && target == STATUS_ON_REVIEW) {
        return L"Отправить заявку на проверку может назначенный исполнитель или администратор";
    }
    if (ticket.status == STATUS_ON_REVIEW && target == STATUS_CLOSED) {
        return L"Закрыть заявку может автор заявки или администратор";
    }
    if (ticket.status == STATUS_ON_REVIEW && target == STATUS_IN_PROGRESS) {
        return L"Вернуть заявку в работу может автор заявки или администратор";
    }
    return L"Недостаточно прав для этого перехода";
}

sqlite3* g_db = nullptr;
std::wstring g_dbError;
std::filesystem::path g_appDir;
std::filesystem::path g_uploadDir;
std::filesystem::path g_emailDir;

struct SmtpSettings {
    std::wstring server;
    int port = 465;
    std::wstring user;
    std::wstring password;
    std::wstring from_email;
    std::wstring from_name = L"Service Desk";
    bool use_ssl = true;
};

SmtpSettings g_smtp;

bool isValidEmail(const std::wstring& email) {
    if (email.size() < 5 || email.size() > 120) {
        return false;
    }
    if (email.find_first_of(L" \t\r\n") != std::wstring::npos) {
        return false;
    }
    size_t at = email.find(L'@');
    if (at == std::wstring::npos || at == 0 || at + 1 >= email.size() ||
        email.find(L'@', at + 1) != std::wstring::npos) {
        return false;
    }
    std::wstring domain = email.substr(at + 1);
    size_t dot = domain.find(L'.');
    if (dot == std::wstring::npos || dot == 0 || dot + 1 >= domain.size()) {
        return false;
    }
    if (email.front() == L'.' || email.back() == L'.' || domain.front() == L'.' || domain.back() == L'.') {
        return false;
    }
    return true;
}

std::filesystem::path smtpIniFile() {
    return g_appDir / L"data" / L"smtp.ini";
}

void loadSmtpSettings() {
    g_smtp = SmtpSettings{};
    std::ifstream in(toUtf8(smtpIniFile().wstring()), std::ios::binary);
    if (!in) {
        return;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::wstring text = fromUtf8(line);
        size_t eq = text.find(L'=');
        if (eq == std::wstring::npos) {
            continue;
        }
        std::wstring key = trimW(text.substr(0, eq));
        std::wstring value = text.substr(eq + 1);
        if (key == L"server") {
            g_smtp.server = trimW(value);
        } else if (key == L"port") {
            int port = 0;
            std::wistringstream inPort(trimW(value));
            if ((inPort >> port) && port > 0 && port <= 65535) {
                g_smtp.port = port;
            }
        } else if (key == L"user") {
            g_smtp.user = trimW(value);
        } else if (key == L"password") {
            g_smtp.password = value;
        } else if (key == L"from_email") {
            g_smtp.from_email = trimW(value);
        } else if (key == L"from_name") {
            g_smtp.from_name = trimW(value);
        } else if (key == L"use_ssl") {
            g_smtp.use_ssl = trimW(value) == L"1";
        }
    }
    if (g_smtp.from_name.empty()) {
        g_smtp.from_name = L"Service Desk";
    }
}

bool saveSmtpSettings() {
    std::wstring text;
    text += L"server=" + g_smtp.server + L"\n";
    text += L"port=" + std::to_wstring(g_smtp.port) + L"\n";
    text += L"user=" + g_smtp.user + L"\n";
    text += L"password=" + g_smtp.password + L"\n";
    text += L"from_email=" + g_smtp.from_email + L"\n";
    text += L"from_name=" + g_smtp.from_name + L"\n";
    text += std::wstring(g_smtp.use_ssl ? L"use_ssl=1\n" : L"use_ssl=0\n");
    std::ofstream out(toUtf8(smtpIniFile().wstring()), std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out << toUtf8(text);
    return out.good();
}

void setDbError() {
    g_dbError = fromUtf8(g_db ? sqlite3_errmsg(g_db) : "база данных не открыта");
}

bool execSql(const std::wstring& sql) {
    if (g_db == nullptr) {
        g_dbError = L"база данных не открыта";
        return false;
    }
    std::string utf8 = toUtf8(sql);
    char* message = nullptr;
    int rc = sqlite3_exec(g_db, utf8.c_str(), nullptr, nullptr, &message);
    if (rc != SQLITE_OK) {
        g_dbError = message ? fromUtf8(message) : fromUtf8(sqlite3_errmsg(g_db));
        if (message != nullptr) {
            sqlite3_free(message);
        }
        return false;
    }
    return true;
}

sqlite3_stmt* prepareSql(const std::wstring& sql) {
    if (g_db == nullptr) {
        g_dbError = L"база данных не открыта";
        return nullptr;
    }
    sqlite3_stmt* stmt = nullptr;
    std::string utf8 = toUtf8(sql);
    if (sqlite3_prepare_v2(g_db, utf8.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        setDbError();
        return nullptr;
    }
    return stmt;
}

void bindTextW(sqlite3_stmt* stmt, int index, const std::wstring& value) {
    std::string utf8 = toUtf8(value);
    sqlite3_bind_text(stmt, index, utf8.c_str(), static_cast<int>(utf8.size()), SQLITE_TRANSIENT);
}

std::wstring columnTextW(sqlite3_stmt* stmt, int column) {
    const unsigned char* value = sqlite3_column_text(stmt, column);
    return value ? fromUtf8(reinterpret_cast<const char*>(value)) : L"";
}

bool beginTx() {
    return execSql(L"BEGIN IMMEDIATE;");
}

bool commitTx() {
    return execSql(L"COMMIT;");
}

void rollbackTx() {
    execSql(L"ROLLBACK;");
}

int scalarInt(const std::wstring& sql) {
    sqlite3_stmt* stmt = prepareSql(sql);
    if (stmt == nullptr) {
        return -1;
    }
    int value = -1;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        value = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return value;
}

bool insertLog(int userId, const std::wstring& action, const std::wstring& details, const std::wstring& when) {
    sqlite3_stmt* stmt = prepareSql(L"INSERT INTO logs (user_id, action, details, created_at) VALUES (?, ?, ?, ?)");
    if (stmt == nullptr) {
        return false;
    }
    if (userId > 0) {
        sqlite3_bind_int(stmt, 1, userId);
    } else {
        sqlite3_bind_null(stmt, 1);
    }
    bindTextW(stmt, 2, action);
    bindTextW(stmt, 3, details);
    bindTextW(stmt, 4, when);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool insertHistory(int ticketId, int userId, const std::wstring& action, const std::wstring& details,
                   const std::wstring& when) {
    sqlite3_stmt* stmt = prepareSql(L"INSERT INTO history (ticket_id, user_id, action, details, changed_at) VALUES (?, ?, ?, ?, ?)");
    if (stmt == nullptr) {
        return false;
    }
    sqlite3_bind_int(stmt, 1, ticketId);
    sqlite3_bind_int(stmt, 2, userId);
    bindTextW(stmt, 3, action);
    bindTextW(stmt, 4, details);
    bindTextW(stmt, 5, when);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool touchTicket(int ticketId, const std::wstring& when) {
    sqlite3_stmt* stmt = prepareSql(L"UPDATE tickets SET updated_at = ? WHERE id = ?");
    if (stmt == nullptr) {
        return false;
    }
    bindTextW(stmt, 1, when);
    sqlite3_bind_int(stmt, 2, ticketId);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool insertCategoryRaw(const std::wstring& name, const std::wstring& when) {
    sqlite3_stmt* stmt = prepareSql(L"INSERT INTO categories (name, created_at) VALUES (?, ?)");
    if (stmt == nullptr) {
        return false;
    }
    bindTextW(stmt, 1, name);
    bindTextW(stmt, 2, when);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    return ok;
}

bool columnExists(const std::wstring& table, const std::wstring& column) {
    sqlite3_stmt* stmt = prepareSql(L"PRAGMA table_info(" + table + L");");
    if (stmt == nullptr) {
        return false;
    }
    bool found = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (columnTextW(stmt, 1) == column) {
            found = true;
            break;
        }
    }
    sqlite3_finalize(stmt);
    return found;
}

bool initDatabase(std::wstring& error) {
    wchar_t exePath[MAX_PATH] = L"";
    DWORD length = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    if (length == 0 || length == MAX_PATH) {
        error = L"Не удалось определить папку программы";
        return false;
    }
    g_appDir = std::filesystem::path(exePath).parent_path();
    g_uploadDir = g_appDir / L"uploads";
    g_emailDir = g_appDir / L"emails";

    std::error_code ec;
    std::filesystem::create_directories(g_appDir / L"data", ec);
    if (ec) {
        error = L"Не удалось создать папку data рядом с программой";
        return false;
    }
    std::filesystem::create_directories(g_uploadDir, ec);
    if (ec) {
        error = L"Не удалось создать папку uploads рядом с программой";
        return false;
    }
    std::filesystem::create_directories(g_emailDir, ec);
    if (ec) {
        error = L"Не удалось создать папку emails рядом с программой";
        return false;
    }

    std::wstring dbPath = (g_appDir / L"data" / L"servicedesk.db").wstring();
    std::string dbPathUtf8 = toUtf8(dbPath);
    if (sqlite3_open(dbPathUtf8.c_str(), &g_db) != SQLITE_OK) {
        error = L"Не удалось открыть data\\servicedesk.db: ";
        error += g_db ? fromUtf8(sqlite3_errmsg(g_db)) : L"неизвестная ошибка";
        if (g_db != nullptr) {
            sqlite3_close(g_db);
            g_db = nullptr;
        }
        return false;
    }
    if (!execSql(L"PRAGMA foreign_keys = ON;")) {
        error = g_dbError;
        return false;
    }

    const wchar_t* schema = LR"SQL(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            login TEXT NOT NULL COLLATE NOCASE UNIQUE,
            password TEXT NOT NULL,
            full_name TEXT NOT NULL,
            email TEXT NOT NULL DEFAULT '',
            role INTEGER NOT NULL CHECK (role IN (1, 2, 3)),
            created_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS categories (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT NOT NULL COLLATE NOCASE UNIQUE,
            created_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS tickets (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            title TEXT NOT NULL,
            description TEXT NOT NULL,
            category_id INTEGER NOT NULL REFERENCES categories(id),
            priority INTEGER NOT NULL CHECK (priority BETWEEN 1 AND 4),
            status INTEGER NOT NULL DEFAULT 1 CHECK (status BETWEEN 1 AND 5),
            author_id INTEGER NOT NULL REFERENCES users(id),
            assignee_id INTEGER REFERENCES users(id),
            created_at TEXT NOT NULL,
            updated_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS attachments (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            ticket_id INTEGER NOT NULL REFERENCES tickets(id) ON DELETE CASCADE,
            original_name TEXT NOT NULL,
            stored_name TEXT NOT NULL,
            file_size INTEGER NOT NULL,
            uploaded_by INTEGER NOT NULL REFERENCES users(id),
            uploaded_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS history (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            ticket_id INTEGER NOT NULL REFERENCES tickets(id) ON DELETE CASCADE,
            user_id INTEGER NOT NULL REFERENCES users(id),
            action TEXT NOT NULL,
            details TEXT NOT NULL,
            changed_at TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS logs (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            user_id INTEGER REFERENCES users(id) ON DELETE SET NULL,
            action TEXT NOT NULL,
            details TEXT NOT NULL,
            created_at TEXT NOT NULL
        );

        CREATE INDEX IF NOT EXISTS idx_tickets_author ON tickets(author_id);
        CREATE INDEX IF NOT EXISTS idx_tickets_assignee ON tickets(assignee_id);
        CREATE INDEX IF NOT EXISTS idx_history_ticket ON history(ticket_id);
        CREATE INDEX IF NOT EXISTS idx_attachments_ticket ON attachments(ticket_id);
    )SQL";
    if (!execSql(schema)) {
        error = g_dbError;
        return false;
    }

    // в старых базах колонки email ещё нет, поэтому добавляем её на лету
    if (!columnExists(L"users", L"email")) {
        if (!execSql(L"ALTER TABLE users ADD COLUMN email TEXT NOT NULL DEFAULT '';")) {
            error = g_dbError;
            return false;
        }
    }

    int usersCount = scalarInt(L"SELECT COUNT(*) FROM users");
    if (usersCount < 0) {
        error = g_dbError;
        return false;
    }
    if (usersCount == 0) {
        sqlite3_stmt* stmt = prepareSql(
            L"INSERT INTO users (login, password, full_name, email, role, created_at) VALUES (?, ?, ?, ?, ?, ?)");
        if (stmt == nullptr) {
            error = g_dbError;
            return false;
        }
        bindTextW(stmt, 1, L"admin");
        bindTextW(stmt, 2, L"admin");
        bindTextW(stmt, 3, L"Администратор");
        bindTextW(stmt, 4, L"admin@example.com");
        sqlite3_bind_int(stmt, 5, ROLE_ADMIN);
        bindTextW(stmt, 6, nowString());
        bool ok = sqlite3_step(stmt) == SQLITE_DONE;
        if (!ok) {
            setDbError();
        }
        sqlite3_finalize(stmt);
        if (!ok) {
            error = g_dbError;
            return false;
        }
    }
    if (!execSql(L"UPDATE users SET email = 'admin@example.com' WHERE login = 'admin' COLLATE NOCASE AND email = '';")) {
        error = g_dbError;
        return false;
    }

    int categoriesCount = scalarInt(L"SELECT COUNT(*) FROM categories");
    if (categoriesCount < 0) {
        error = g_dbError;
        return false;
    }
    if (categoriesCount == 0) {
        std::wstring now = nowString();
        if (!insertCategoryRaw(L"Оборудование", now) || !insertCategoryRaw(L"Программное обеспечение", now)) {
            error = g_dbError;
            return false;
        }
    }
    loadSmtpSettings();
    return true;
}

void writeLog(int userId, const std::wstring& action, const std::wstring& details) {
    insertLog(userId, action, details, nowString());
}

Result loginUser(const std::wstring& loginValue, const std::wstring& password, User& user) {
    std::wstring loginName = trimW(loginValue);
    if (loginName.empty() || password.empty()) {
        writeLog(0, L"Неудачный вход", L"Пустой логин или пароль");
        return {false, L"Введите логин и пароль"};
    }

    sqlite3_stmt* stmt = prepareSql(
        L"SELECT id, login, full_name, email, role FROM users WHERE login = ? COLLATE NOCASE AND password = ?");
    if (stmt == nullptr) {
        return {false, L"Ошибка базы данных: " + g_dbError};
    }
    bindTextW(stmt, 1, loginName);
    bindTextW(stmt, 2, password);
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user.id = sqlite3_column_int(stmt, 0);
        user.login = columnTextW(stmt, 1);
        user.full_name = columnTextW(stmt, 2);
        user.email = columnTextW(stmt, 3);
        user.role = sqlite3_column_int(stmt, 4);
        found = true;
    }
    sqlite3_finalize(stmt);

    if (found) {
        writeLog(user.id, L"Вход в систему", L"Пользователь " + user.login + L" вошёл в систему");
        return {true, L"Добро пожаловать, " + user.full_name + L" (" + roleName(user.role) + L")!"};
    }
    writeLog(0, L"Неудачный вход", L"Логин: " + loginName);
    return {false, L"Неверный логин или пароль"};
}

std::wstring ticketSelectSql() {
    return L"SELECT t.id, t.title, t.description, t.category_id, c.name, t.priority, t.status, "
           L"t.author_id, a.full_name, a.email, COALESCE(t.assignee_id, 0), COALESCE(e.full_name, ''), "
           L"COALESCE(e.email, ''), t.created_at, t.updated_at "
           L"FROM tickets t "
           L"JOIN categories c ON c.id = t.category_id "
           L"JOIN users a ON a.id = t.author_id "
           L"LEFT JOIN users e ON e.id = t.assignee_id ";
}

Ticket readTicketRow(sqlite3_stmt* stmt) {
    Ticket ticket;
    ticket.id = sqlite3_column_int(stmt, 0);
    ticket.title = columnTextW(stmt, 1);
    ticket.description = columnTextW(stmt, 2);
    ticket.category_id = sqlite3_column_int(stmt, 3);
    ticket.category_name = columnTextW(stmt, 4);
    ticket.priority = sqlite3_column_int(stmt, 5);
    ticket.status = sqlite3_column_int(stmt, 6);
    ticket.author_id = sqlite3_column_int(stmt, 7);
    ticket.author_name = columnTextW(stmt, 8);
    ticket.author_email = columnTextW(stmt, 9);
    ticket.assignee_id = sqlite3_column_int(stmt, 10);
    ticket.assignee_name = columnTextW(stmt, 11);
    ticket.assignee_email = columnTextW(stmt, 12);
    ticket.created_at = columnTextW(stmt, 13);
    ticket.updated_at = columnTextW(stmt, 14);
    return ticket;
}

bool getTicket(int id, Ticket& ticket) {
    sqlite3_stmt* stmt = prepareSql(ticketSelectSql() + L"WHERE t.id = ?");
    if (stmt == nullptr) {
        return false;
    }
    sqlite3_bind_int(stmt, 1, id);
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        ticket = readTicketRow(stmt);
        found = true;
    }
    sqlite3_finalize(stmt);
    return found;
}

std::vector<Ticket> loadTickets(const User& viewer, int filter) {
    std::wstring sql = ticketSelectSql();
    sql += L"WHERE 1 = 1";
    std::vector<int> params;
    if (viewer.role == ROLE_REQUESTER) {
        sql += L" AND t.author_id = ?";
        params.push_back(viewer.id);
    }
    if (filter == FILTER_NEW) {
        sql += L" AND t.status = 1";
    } else if (filter == FILTER_IN_PROGRESS) {
        sql += L" AND t.status = 2";
    } else if (filter == FILTER_ON_REVIEW) {
        sql += L" AND t.status = 3";
    } else if (filter == FILTER_CLOSED) {
        sql += L" AND t.status = 4";
    } else if (filter == FILTER_REJECTED) {
        sql += L" AND t.status = 5";
    } else if (filter == FILTER_ASSIGNED_TO_ME) {
        sql += L" AND t.assignee_id = ?";
        params.push_back(viewer.id);
    }
    sql += L" ORDER BY t.updated_at DESC, t.id DESC";

    std::vector<Ticket> tickets;
    sqlite3_stmt* stmt = prepareSql(sql);
    if (stmt == nullptr) {
        return tickets;
    }
    for (size_t i = 0; i < params.size(); ++i) {
        sqlite3_bind_int(stmt, static_cast<int>(i) + 1, params[i]);
    }
    while (true) {
        int rc = sqlite3_step(stmt);
        if (rc == SQLITE_ROW) {
            tickets.push_back(readTicketRow(stmt));
        } else {
            break;
        }
    }
    sqlite3_finalize(stmt);
    return tickets;
}

std::vector<Category> loadCategories() {
    std::vector<Category> categories;
    sqlite3_stmt* stmt = prepareSql(L"SELECT id, name FROM categories ORDER BY name");
    if (stmt == nullptr) {
        return categories;
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Category category;
        category.id = sqlite3_column_int(stmt, 0);
        category.name = columnTextW(stmt, 1);
        categories.push_back(category);
    }
    sqlite3_finalize(stmt);
    return categories;
}

int countTicketsInCategory(int categoryId) {
    sqlite3_stmt* stmt = prepareSql(L"SELECT COUNT(*) FROM tickets WHERE category_id = ?");
    if (stmt == nullptr) {
        return -1;
    }
    sqlite3_bind_int(stmt, 1, categoryId);
    int count = -1;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return count;
}

std::vector<User> loadUsersBySql(const std::wstring& sql, int role) {
    std::vector<User> users;
    sqlite3_stmt* stmt = prepareSql(sql);
    if (stmt == nullptr) {
        return users;
    }
    if (role != 0) {
        sqlite3_bind_int(stmt, 1, role);
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        User user;
        user.id = sqlite3_column_int(stmt, 0);
        user.login = columnTextW(stmt, 1);
        user.full_name = columnTextW(stmt, 2);
        user.email = columnTextW(stmt, 3);
        user.role = sqlite3_column_int(stmt, 4);
        users.push_back(user);
    }
    sqlite3_finalize(stmt);
    return users;
}

std::vector<User> loadUsers() {
    return loadUsersBySql(L"SELECT id, login, full_name, email, role FROM users ORDER BY id", 0);
}

std::vector<User> loadExecutors() {
    return loadUsersBySql(L"SELECT id, login, full_name, email, role FROM users WHERE role = ? ORDER BY full_name", ROLE_EXECUTOR);
}

bool getUserById(int id, User& user) {
    sqlite3_stmt* stmt = prepareSql(L"SELECT id, login, full_name, email, role FROM users WHERE id = ?");
    if (stmt == nullptr) {
        return false;
    }
    sqlite3_bind_int(stmt, 1, id);
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        user.id = sqlite3_column_int(stmt, 0);
        user.login = columnTextW(stmt, 1);
        user.full_name = columnTextW(stmt, 2);
        user.email = columnTextW(stmt, 3);
        user.role = sqlite3_column_int(stmt, 4);
        found = true;
    }
    sqlite3_finalize(stmt);
    return found;
}

std::vector<Attachment> loadAttachments(int ticketId) {
    std::vector<Attachment> files;
    sqlite3_stmt* stmt = prepareSql(
        L"SELECT a.id, a.ticket_id, a.original_name, a.stored_name, a.file_size, u.full_name, a.uploaded_at "
        L"FROM attachments a JOIN users u ON u.id = a.uploaded_by "
        L"WHERE a.ticket_id = ? ORDER BY a.id");
    if (stmt == nullptr) {
        return files;
    }
    sqlite3_bind_int(stmt, 1, ticketId);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Attachment file;
        file.id = sqlite3_column_int(stmt, 0);
        file.ticket_id = sqlite3_column_int(stmt, 1);
        file.original_name = columnTextW(stmt, 2);
        file.stored_name = columnTextW(stmt, 3);
        file.file_size = static_cast<long long>(sqlite3_column_int64(stmt, 4));
        file.uploaded_by_name = columnTextW(stmt, 5);
        file.uploaded_at = columnTextW(stmt, 6);
        files.push_back(file);
    }
    sqlite3_finalize(stmt);
    return files;
}

std::vector<HistoryItem> loadHistory(int ticketId) {
    std::vector<HistoryItem> items;
    sqlite3_stmt* stmt = prepareSql(
        L"SELECT h.id, u.full_name, h.action, h.details, h.changed_at "
        L"FROM history h JOIN users u ON u.id = h.user_id "
        L"WHERE h.ticket_id = ? ORDER BY h.id");
    if (stmt == nullptr) {
        return items;
    }
    sqlite3_bind_int(stmt, 1, ticketId);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        HistoryItem item;
        item.id = sqlite3_column_int(stmt, 0);
        item.user_name = columnTextW(stmt, 1);
        item.action = columnTextW(stmt, 2);
        item.details = columnTextW(stmt, 3);
        item.changed_at = columnTextW(stmt, 4);
        items.push_back(item);
    }
    sqlite3_finalize(stmt);
    return items;
}

std::vector<LogItem> loadLogs(int limit) {
    std::vector<LogItem> items;
    sqlite3_stmt* stmt = prepareSql(
        L"SELECT l.id, COALESCE(u.full_name, 'система'), l.action, l.details, l.created_at "
        L"FROM logs l LEFT JOIN users u ON u.id = l.user_id "
        L"ORDER BY l.id DESC LIMIT ?");
    if (stmt == nullptr) {
        return items;
    }
    sqlite3_bind_int(stmt, 1, limit);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        LogItem item;
        item.id = sqlite3_column_int(stmt, 0);
        item.user_name = columnTextW(stmt, 1);
        item.action = columnTextW(stmt, 2);
        item.details = columnTextW(stmt, 3);
        item.created_at = columnTextW(stmt, 4);
        items.push_back(item);
    }
    sqlite3_finalize(stmt);
    return items;
}

bool categoryExists(const std::wstring& name, int exceptId) {
    sqlite3_stmt* stmt = prepareSql(L"SELECT 1 FROM categories WHERE name = ? COLLATE NOCASE AND id <> ? LIMIT 1");
    if (stmt == nullptr) {
        return false;
    }
    bindTextW(stmt, 1, name);
    sqlite3_bind_int(stmt, 2, exceptId);
    bool found = sqlite3_step(stmt) == SQLITE_ROW;
    sqlite3_finalize(stmt);
    return found;
}

bool getCategoryName(int categoryId, std::wstring& name) {
    sqlite3_stmt* stmt = prepareSql(L"SELECT name FROM categories WHERE id = ?");
    if (stmt == nullptr) {
        return false;
    }
    sqlite3_bind_int(stmt, 1, categoryId);
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        name = columnTextW(stmt, 0);
        found = true;
    }
    sqlite3_finalize(stmt);
    return found;
}

bool isValidLogin(const std::wstring& loginName) {
    if (loginName.size() < 3 || loginName.size() > 50) {
        return false;
    }
    for (wchar_t c : loginName) {
        bool latinLetter = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z');
        bool digit = c >= L'0' && c <= L'9';
        if (!latinLetter && !digit && c != L'.' && c != L'_' && c != L'-') {
            return false;
        }
    }
    return true;
}

bool loginExists(const std::wstring& loginName) {
    sqlite3_stmt* stmt = prepareSql(L"SELECT 1 FROM users WHERE login = ? COLLATE NOCASE LIMIT 1");
    if (stmt == nullptr) {
        return false;
    }
    bindTextW(stmt, 1, loginName);
    bool found = sqlite3_step(stmt) == SQLITE_ROW;
    sqlite3_finalize(stmt);
    return found;
}

bool isAllowedExtension(const std::wstring& extension) {
    static const wchar_t* allowed[] = {L"pdf", L"png", L"jpg", L"jpeg", L"txt", L"docx", L"xlsx"};
    for (const wchar_t* item : allowed) {
        if (extension == item) {
            return true;
        }
    }
    return false;
}

Result addUser(const User& admin, const std::wstring& loginValue, const std::wstring& passwordValue,
               const std::wstring& fullNameValue, const std::wstring& emailValue, int role) {
    if (admin.role != ROLE_ADMIN) {
        return {false, L"Добавлять пользователей может только администратор"};
    }
    std::wstring loginName = trimW(loginValue);
    std::wstring password = trimW(passwordValue);
    std::wstring fullName = trimW(fullNameValue);
    std::wstring email = trimW(emailValue);

    if (!isValidLogin(loginName)) {
        return {false, L"Логин должен быть от 3 до 50 символов и состоять из латинских букв, цифр, точки, дефиса или подчёркивания"};
    }
    if (password.size() < 4 || password.size() > 100) {
        return {false, L"Пароль должен быть от 4 до 100 символов"};
    }
    if (fullName.size() < 2 || fullName.size() > 100) {
        return {false, L"ФИО должно быть от 2 до 100 символов"};
    }
    if (!isValidEmail(email)) {
        return {false, L"Введите корректный Email, например user@example.com"};
    }
    if (role < ROLE_REQUESTER || role > ROLE_ADMIN) {
        return {false, L"Роль должна быть 1, 2 или 3"};
    }
    if (loginExists(loginName)) {
        return {false, L"Пользователь с логином «" + loginName + L"» уже существует"};
    }

    sqlite3_stmt* stmt = prepareSql(
        L"INSERT INTO users (login, password, full_name, email, role, created_at) VALUES (?, ?, ?, ?, ?, ?)");
    if (stmt == nullptr) {
        return {false, L"Ошибка базы данных: " + g_dbError};
    }
    bindTextW(stmt, 1, loginName);
    bindTextW(stmt, 2, password);
    bindTextW(stmt, 3, fullName);
    bindTextW(stmt, 4, email);
    sqlite3_bind_int(stmt, 5, role);
    bindTextW(stmt, 6, nowString());
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    if (!ok) {
        return {false, L"Не удалось добавить пользователя: " + g_dbError};
    }
    writeLog(admin.id, L"Создание пользователя",
             L"Логин: " + loginName + L", Email: " + email + L", роль: " + roleName(role));
    return {true, L"Пользователь «" + loginName + L"» добавлен (роль: " + roleName(role) + L", Email: " + email + L")"};
}

Result registerUser(const std::wstring& loginValue, const std::wstring& passwordValue,
                    const std::wstring& fullNameValue, const std::wstring& emailValue, int& newUserId) {
    newUserId = 0;
    std::wstring loginName = trimW(loginValue);
    std::wstring password = trimW(passwordValue);
    std::wstring fullName = trimW(fullNameValue);
    std::wstring email = trimW(emailValue);

    if (!isValidLogin(loginName)) {
        return {false, L"Логин должен быть от 3 до 50 символов и состоять из латинских букв, цифр, точки, дефиса или подчёркивания"};
    }
    if (password.size() < 4 || password.size() > 100) {
        return {false, L"Пароль должен быть от 4 до 100 символов"};
    }
    if (fullName.size() < 2 || fullName.size() > 100) {
        return {false, L"ФИО должно быть от 2 до 100 символов"};
    }
    if (!isValidEmail(email)) {
        return {false, L"Введите корректный Email, например user@example.com"};
    }
    if (loginExists(loginName)) {
        return {false, L"Пользователь с логином «" + loginName + L"» уже существует"};
    }

    sqlite3_stmt* stmt = prepareSql(
        L"INSERT INTO users (login, password, full_name, email, role, created_at) VALUES (?, ?, ?, ?, ?, ?)");
    if (stmt == nullptr) {
        return {false, L"Ошибка базы данных: " + g_dbError};
    }
    bindTextW(stmt, 1, loginName);
    bindTextW(stmt, 2, password);
    bindTextW(stmt, 3, fullName);
    bindTextW(stmt, 4, email);
    sqlite3_bind_int(stmt, 5, ROLE_REQUESTER);
    bindTextW(stmt, 6, nowString());
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    if (!ok) {
        return {false, L"Не удалось зарегистрировать пользователя: " + g_dbError};
    }
    newUserId = static_cast<int>(sqlite3_last_insert_rowid(g_db));
    writeLog(newUserId, L"Регистрация пользователя",
             L"Логин: " + loginName + L", Email: " + email + L", роль: " + roleName(ROLE_REQUESTER));
    return {true, L"Пользователь «" + loginName + L"» зарегистрирован. Теперь можно войти."};
}

Result changeUserEmail(const User& admin, int userId, const std::wstring& emailValue) {
    if (admin.role != ROLE_ADMIN) {
        return {false, L"Менять Email может только администратор"};
    }
    std::wstring email = trimW(emailValue);
    if (!isValidEmail(email)) {
        return {false, L"Введите корректный Email, например user@example.com"};
    }
    User target;
    if (!getUserById(userId, target)) {
        return {false, L"Пользователь не найден"};
    }
    if (target.email == email) {
        return {false, L"У пользователя «" + target.login + L"» уже указан этот Email"};
    }

    sqlite3_stmt* stmt = prepareSql(L"UPDATE users SET email = ? WHERE id = ?");
    if (stmt == nullptr) {
        return {false, L"Ошибка базы данных: " + g_dbError};
    }
    bindTextW(stmt, 1, email);
    sqlite3_bind_int(stmt, 2, userId);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    if (!ok) {
        return {false, L"Не удалось изменить Email: " + g_dbError};
    }
    std::wstring oldEmail = target.email.empty() ? L"(пусто)" : target.email;
    writeLog(admin.id, L"Изменение Email пользователя", L"Пользователь " + target.login + L": " + oldEmail + L" -> " + email);
    return {true, L"Email пользователя «" + target.login + L"» изменён на " + email};
}

Result changeUserRole(const User& admin, int userId, int newRole) {
    if (admin.role != ROLE_ADMIN) {
        return {false, L"Менять роли может только администратор"};
    }
    if (newRole < ROLE_REQUESTER || newRole > ROLE_ADMIN) {
        return {false, L"Роль должна быть 1, 2 или 3"};
    }
    if (userId == admin.id) {
        return {false, L"Нельзя менять роль самому себе — так можно остаться без администратора"};
    }
    User target;
    if (!getUserById(userId, target)) {
        return {false, L"Пользователь не найден"};
    }
    if (target.role == newRole) {
        return {false, L"У пользователя «" + target.login + L"» уже роль «" + roleName(newRole) + L"»"};
    }

    sqlite3_stmt* stmt = prepareSql(L"UPDATE users SET role = ? WHERE id = ?");
    if (stmt == nullptr) {
        return {false, L"Ошибка базы данных: " + g_dbError};
    }
    sqlite3_bind_int(stmt, 1, newRole);
    sqlite3_bind_int(stmt, 2, userId);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    if (!ok) {
        return {false, L"Не удалось изменить роль: " + g_dbError};
    }
    writeLog(admin.id, L"Изменение роли пользователя",
             L"Пользователь " + target.login + L": " + roleName(target.role) + L" -> " + roleName(newRole));
    return {true, L"Роль пользователя «" + target.login + L"» изменена: " + roleName(target.role) + L" -> " + roleName(newRole)};
}

Result addCategory(const User& admin, const std::wstring& nameValue) {
    if (admin.role != ROLE_ADMIN) {
        return {false, L"Добавлять категории может только администратор"};
    }
    std::wstring name = trimW(nameValue);
    if (name.size() < 2 || name.size() > 100) {
        return {false, L"Название категории должно быть от 2 до 100 символов"};
    }
    if (categoryExists(name, 0)) {
        return {false, L"Категория «" + name + L"» уже существует"};
    }
    if (!insertCategoryRaw(name, nowString())) {
        return {false, L"Не удалось добавить категорию: " + g_dbError};
    }
    writeLog(admin.id, L"Добавление категории", L"Категория «" + name + L"»");
    return {true, L"Категория «" + name + L"» добавлена"};
}

Result deleteCategory(const User& admin, int categoryId) {
    if (admin.role != ROLE_ADMIN) {
        return {false, L"Удалять категории может только администратор"};
    }
    std::wstring name;
    if (!getCategoryName(categoryId, name)) {
        return {false, L"Категория не найдена"};
    }
    int ticketCount = countTicketsInCategory(categoryId);
    if (ticketCount < 0) {
        return {false, L"Не удалось проверить категорию: " + g_dbError};
    }
    if (ticketCount > 0) {
        return {false, L"Нельзя удалить категорию «" + name + L"»: к ней привязано заявок — " + std::to_wstring(ticketCount)};
    }

    sqlite3_stmt* stmt = prepareSql(L"DELETE FROM categories WHERE id = ?");
    if (stmt == nullptr) {
        return {false, L"Ошибка базы данных: " + g_dbError};
    }
    sqlite3_bind_int(stmt, 1, categoryId);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) {
        setDbError();
    }
    sqlite3_finalize(stmt);
    if (!ok) {
        return {false, L"Не удалось удалить категорию: " + g_dbError};
    }
    writeLog(admin.id, L"Удаление категории", L"Категория «" + name + L"»");
    return {true, L"Категория «" + name + L"» удалена"};
}

Result createTicket(const User& author, const std::wstring& titleValue, const std::wstring& descriptionValue,
                    int categoryId, int priority, int& newTicketId) {
    newTicketId = 0;
    std::wstring title = trimW(titleValue);
    std::wstring description = trimW(descriptionValue);

    if (title.size() < 3 || title.size() > 150) {
        return {false, L"Тема должна быть от 3 до 150 символов"};
    }
    if (description.size() < 5 || description.size() > 5000) {
        return {false, L"Описание должно быть от 5 до 5000 символов"};
    }
    if (priority < PRIORITY_LOW || priority > PRIORITY_CRITICAL) {
        return {false, L"Приоритет должен быть от 1 до 4"};
    }
    std::wstring categoryName;
    if (!getCategoryName(categoryId, categoryName)) {
        return {false, L"Выберите категорию из списка"};
    }

    std::wstring now = nowString();
    if (!beginTx()) {
        return {false, L"Не удалось начать транзакцию: " + g_dbError};
    }
    sqlite3_stmt* stmt = prepareSql(
        L"INSERT INTO tickets (title, description, category_id, priority, status, author_id, assignee_id, created_at, updated_at) "
        L"VALUES (?, ?, ?, ?, ?, ?, NULL, ?, ?)");
    bool inserted = false;
    if (stmt != nullptr) {
        bindTextW(stmt, 1, title);
        bindTextW(stmt, 2, description);
        sqlite3_bind_int(stmt, 3, categoryId);
        sqlite3_bind_int(stmt, 4, priority);
        sqlite3_bind_int(stmt, 5, STATUS_NEW);
        sqlite3_bind_int(stmt, 6, author.id);
        bindTextW(stmt, 7, now);
        bindTextW(stmt, 8, now);
        inserted = sqlite3_step(stmt) == SQLITE_DONE;
        if (!inserted) {
            setDbError();
        }
        sqlite3_finalize(stmt);
    }
    if (!inserted) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось создать заявку: " + reason};
    }

    newTicketId = static_cast<int>(sqlite3_last_insert_rowid(g_db));
    bool ok = insertHistory(newTicketId, author.id, L"Создание заявки", L"Заявка создана в статусе «Новая»", now) &&
              insertLog(author.id, L"Создание заявки",
                        L"Заявка №" + std::to_wstring(newTicketId) + L" «" + title + L"»", now);
    if (!ok) {
        std::wstring reason = g_dbError;
        rollbackTx();
        newTicketId = 0;
        return {false, L"Не удалось сохранить историю заявки: " + reason};
    }
    if (!commitTx()) {
        std::wstring reason = g_dbError;
        rollbackTx();
        newTicketId = 0;
        return {false, L"Не удалось зафиксировать транзакцию: " + reason};
    }
    return {true, L"Заявка №" + std::to_wstring(newTicketId) + L" создана"};
}

Result updateTicket(int ticketId, const User& user, const std::wstring& titleValue,
                    const std::wstring& descriptionValue, int categoryId, int priority) {
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        return {false, L"Заявка не найдена"};
    }
    if (!canEditTicket(user, ticket)) {
        return {false, L"Недостаточно прав для редактирования этой заявки"};
    }

    std::wstring title = trimW(titleValue);
    std::wstring description = trimW(descriptionValue);
    if (title.size() < 3 || title.size() > 150) {
        return {false, L"Тема должна быть от 3 до 150 символов"};
    }
    if (description.size() < 5 || description.size() > 5000) {
        return {false, L"Описание должно быть от 5 до 5000 символов"};
    }
    if (priority < PRIORITY_LOW || priority > PRIORITY_CRITICAL) {
        return {false, L"Приоритет должен быть от 1 до 4"};
    }
    std::wstring newCategoryName;
    if (!getCategoryName(categoryId, newCategoryName)) {
        return {false, L"Категория не найдена"};
    }

    std::vector<std::wstring> changes;
    std::vector<std::wstring> changedFields;
    if (title != ticket.title) {
        changes.push_back(L"Тема: «" + ticket.title + L"» -> «" + title + L"»");
        changedFields.push_back(L"тема");
    }
    if (description != ticket.description) {
        changes.push_back(L"Описание изменено (было " + std::to_wstring(ticket.description.size()) +
                          L" симв., стало " + std::to_wstring(description.size()) + L")");
        changedFields.push_back(L"описание");
    }
    if (categoryId != ticket.category_id) {
        changes.push_back(L"Категория: «" + ticket.category_name + L"» -> «" + newCategoryName + L"»");
        changedFields.push_back(L"категория");
    }
    if (priority != ticket.priority) {
        changes.push_back(L"Приоритет: " + priorityName(ticket.priority) + L" -> " + priorityName(priority));
        changedFields.push_back(L"приоритет");
    }
    if (changes.empty()) {
        return {true, L"Изменений нет"};
    }

    std::wstring now = nowString();
    if (!beginTx()) {
        return {false, L"Не удалось начать транзакцию: " + g_dbError};
    }
    sqlite3_stmt* stmt = prepareSql(
        L"UPDATE tickets SET title = ?, description = ?, category_id = ?, priority = ?, updated_at = ? WHERE id = ?");
    bool updated = false;
    if (stmt != nullptr) {
        bindTextW(stmt, 1, title);
        bindTextW(stmt, 2, description);
        sqlite3_bind_int(stmt, 3, categoryId);
        sqlite3_bind_int(stmt, 4, priority);
        bindTextW(stmt, 5, now);
        sqlite3_bind_int(stmt, 6, ticketId);
        updated = sqlite3_step(stmt) == SQLITE_DONE;
        if (!updated) {
            setDbError();
        }
        sqlite3_finalize(stmt);
    }
    if (!updated) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось сохранить изменения: " + reason};
    }

    bool ok = true;
    for (const std::wstring& change : changes) {
        if (!insertHistory(ticketId, user.id, L"Редактирование заявки", change, now)) {
            ok = false;
            break;
        }
    }
    std::wstring fieldsText;
    for (size_t i = 0; i < changedFields.size(); ++i) {
        if (i > 0) {
            fieldsText += L", ";
        }
        fieldsText += changedFields[i];
    }
    if (ok) {
        ok = insertLog(user.id, L"Редактирование заявки", L"Заявка №" + std::to_wstring(ticketId) + L": " + fieldsText, now);
    }
    if (!ok) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось записать историю: " + reason};
    }
    if (!commitTx()) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось зафиксировать транзакцию: " + reason};
    }
    return {true, L"Изменения сохранены"};
}

Result changeStatus(int ticketId, const User& user, int target) {
    if (target < STATUS_NEW || target > STATUS_REJECTED) {
        return {false, L"Неизвестный статус"};
    }
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        return {false, L"Заявка не найдена"};
    }
    if (ticket.status == target) {
        return {false, L"Заявка уже находится в статусе «" + statusName(target) + L"»"};
    }

    // проверяем, можно ли перевести заявку в этот статус
    if (!isTransitionAllowed(ticket.status, target)) {
        return {false, transitionDeniedReason(user, ticket, target)};
    }
    if (!canChangeTicketStatus(user, ticket, target)) {
        return {false, transitionDeniedReason(user, ticket, target)};
    }

    // при взятии новой заявки исполнитель сам становится исполнителем
    bool autoAssign = ticket.status == STATUS_NEW && target == STATUS_IN_PROGRESS &&
                      ticket.assignee_id == 0 && user.role == ROLE_EXECUTOR;
    std::wstring now = nowString();

    if (!beginTx()) {
        return {false, L"Не удалось начать транзакцию: " + g_dbError};
    }
    sqlite3_stmt* stmt = nullptr;
    if (autoAssign) {
        stmt = prepareSql(L"UPDATE tickets SET status = ?, assignee_id = ?, updated_at = ? WHERE id = ?");
    } else {
        stmt = prepareSql(L"UPDATE tickets SET status = ?, updated_at = ? WHERE id = ?");
    }
    bool updated = false;
    if (stmt != nullptr) {
        sqlite3_bind_int(stmt, 1, target);
        if (autoAssign) {
            sqlite3_bind_int(stmt, 2, user.id);
            bindTextW(stmt, 3, now);
            sqlite3_bind_int(stmt, 4, ticketId);
        } else {
            bindTextW(stmt, 2, now);
            sqlite3_bind_int(stmt, 3, ticketId);
        }
        updated = sqlite3_step(stmt) == SQLITE_DONE;
        if (!updated) {
            setDbError();
        }
        sqlite3_finalize(stmt);
    }
    if (!updated) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось изменить статус: " + reason};
    }

    bool ok = insertHistory(ticketId, user.id, L"Смена статуса",
                            statusName(ticket.status) + L" -> " + statusName(target), now);
    if (ok && autoAssign) {
        ok = insertHistory(ticketId, user.id, L"Назначение исполнителя",
                           L"Не назначен -> " + user.full_name + L" (автоматически при взятии в работу)", now);
    }
    if (ok) {
        ok = insertLog(user.id, L"Смена статуса заявки",
                       L"Заявка №" + std::to_wstring(ticketId) + L": " + statusName(ticket.status) +
                       L" -> " + statusName(target), now);
    }
    if (!ok) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось записать историю: " + reason};
    }
    if (!commitTx()) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось зафиксировать транзакцию: " + reason};
    }
    return {true, L"Статус заявки №" + std::to_wstring(ticketId) + L" изменён: " +
                  statusName(ticket.status) + L" -> " + statusName(target)};
}

Result assignTicket(int ticketId, const User& admin, int assigneeId) {
    if (admin.role != ROLE_ADMIN) {
        return {false, L"Назначать исполнителя может только администратор"};
    }
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        return {false, L"Заявка не найдена"};
    }
    if (isTerminalStatus(ticket.status)) {
        return {false, L"Нельзя менять исполнителя у закрытой или отклонённой заявки"};
    }
    User assignee;
    if (!getUserById(assigneeId, assignee) || assignee.role != ROLE_EXECUTOR) {
        return {false, L"Выбранный пользователь не является исполнителем"};
    }
    if (ticket.assignee_id == assignee.id) {
        return {false, L"Исполнитель «" + assignee.full_name + L"» уже назначен на эту заявку"};
    }

    std::wstring oldAssignee = ticket.assignee_name.empty() ? L"Не назначен" : ticket.assignee_name;
    std::wstring now = nowString();
    if (!beginTx()) {
        return {false, L"Не удалось начать транзакцию: " + g_dbError};
    }
    sqlite3_stmt* stmt = prepareSql(L"UPDATE tickets SET assignee_id = ?, updated_at = ? WHERE id = ?");
    bool updated = false;
    if (stmt != nullptr) {
        sqlite3_bind_int(stmt, 1, assignee.id);
        bindTextW(stmt, 2, now);
        sqlite3_bind_int(stmt, 3, ticketId);
        updated = sqlite3_step(stmt) == SQLITE_DONE;
        if (!updated) {
            setDbError();
        }
        sqlite3_finalize(stmt);
    }
    if (!updated) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось назначить исполнителя: " + reason};
    }

    bool ok = insertHistory(ticketId, admin.id, L"Назначение исполнителя",
                            L"Исполнитель: " + oldAssignee + L" -> " + assignee.full_name, now) &&
              insertLog(admin.id, L"Назначение исполнителя",
                        L"Заявка №" + std::to_wstring(ticketId) + L": " + oldAssignee + L" -> " + assignee.full_name, now);
    if (!ok) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось записать историю: " + reason};
    }
    if (!commitTx()) {
        std::wstring reason = g_dbError;
        rollbackTx();
        return {false, L"Не удалось зафиксировать транзакцию: " + reason};
    }
    return {true, L"Исполнитель «" + assignee.full_name + L"» назначен на заявку №" + std::to_wstring(ticketId)};
}

Result attachFile(int ticketId, const User& user, const std::wstring& sourceValue) {
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        return {false, L"Заявка не найдена"};
    }
    if (!canViewTicket(user, ticket)) {
        return {false, L"Нет доступа к этой заявке"};
    }
    if (isTerminalStatus(ticket.status)) {
        return {false, L"Нельзя прикреплять файлы к закрытой или отклонённой заявке"};
    }

    std::wstring sourceText = trimW(sourceValue);
    if (sourceText.size() >= 2 && sourceText.front() == L'"' && sourceText.back() == L'"') {
        sourceText = sourceText.substr(1, sourceText.size() - 2);
    }
    if (sourceText.empty()) {
        return {false, L"Путь к файлу не указан"};
    }

    namespace fs = std::filesystem;
    fs::path source(sourceText);
    std::error_code ec;
    bool exists = fs::exists(source, ec);
    if (ec || !exists) {
        return {false, L"Файл не найден: " + sourceText};
    }
    if (!fs::is_regular_file(source, ec) || ec) {
        return {false, L"Указанный путь не является файлом"};
    }

    std::wstring extension = toLowerAsciiW(source.extension().wstring());
    if (!extension.empty() && extension[0] == L'.') {
        extension.erase(0, 1);
    }
    if (!isAllowedExtension(extension)) {
        return {false, L"Недопустимое расширение файла. Можно прикреплять только PDF, PNG, JPG/JPEG, TXT, DOCX и XLSX"};
    }

    std::uintmax_t size = fs::file_size(source, ec);
    if (ec) {
        return {false, L"Не удалось определить размер файла"};
    }
    const std::uintmax_t maxSize = 5ULL * 1024ULL * 1024ULL;
    if (size > maxSize) {
        return {false, L"Файл слишком большой: " + formatBytes(static_cast<long long>(size)) +
                       L". Максимальный размер — 5 МБ"};
    }

    fs::create_directories(g_uploadDir, ec);
    std::wstring stamp = nowString(L"%Y%m%d_%H%M%S");
    std::wstring storedName;
    fs::path destination;
    int counter = 1;
    while (true) {
        storedName = L"ticket_" + std::to_wstring(ticketId) + L"_" + stamp + L"_" +
                     std::to_wstring(counter) + L"." + extension;
        destination = g_uploadDir / storedName;
        ec.clear();
        if (!fs::exists(destination, ec)) {
            break;
        }
        ++counter;
    }

    fs::copy_file(source, destination, fs::copy_options::none, ec);
    if (ec) {
        return {false, L"Не удалось скопировать файл в папку uploads"};
    }

    std::wstring originalName = source.filename().wstring();
    std::wstring now = nowString();
    std::wstring reason;

    if (!beginTx()) {
        reason = g_dbError;
        fs::remove(destination, ec);
        return {false, L"Не удалось начать транзакцию: " + reason};
    }

    sqlite3_stmt* stmt = prepareSql(
        L"INSERT INTO attachments (ticket_id, original_name, stored_name, file_size, uploaded_by, uploaded_at) "
        L"VALUES (?, ?, ?, ?, ?, ?)");
    bool inserted = false;
    if (stmt != nullptr) {
        sqlite3_bind_int(stmt, 1, ticketId);
        bindTextW(stmt, 2, originalName);
        bindTextW(stmt, 3, storedName);
        sqlite3_bind_int64(stmt, 4, static_cast<sqlite3_int64>(size));
        sqlite3_bind_int(stmt, 5, user.id);
        bindTextW(stmt, 6, now);
        inserted = sqlite3_step(stmt) == SQLITE_DONE;
        if (!inserted) {
            setDbError();
        }
        sqlite3_finalize(stmt);
    }
    if (!inserted) {
        reason = g_dbError;
        rollbackTx();
        fs::remove(destination, ec);
        return {false, L"Не удалось сохранить вложение: " + reason};
    }

    bool ok = insertHistory(ticketId, user.id, L"Добавлено вложение",
                            L"Файл «" + originalName + L"» (" + formatBytes(static_cast<long long>(size)) + L")", now) &&
              touchTicket(ticketId, now) &&
              insertLog(user.id, L"Добавление вложения",
                        L"Заявка №" + std::to_wstring(ticketId) + L": файл «" + originalName + L"» (" +
                        formatBytes(static_cast<long long>(size)) + L")", now);
    if (!ok) {
        reason = g_dbError;
        rollbackTx();
        fs::remove(destination, ec);
        return {false, L"Не удалось записать вложение в историю: " + reason};
    }
    if (!commitTx()) {
        reason = g_dbError;
        rollbackTx();
        fs::remove(destination, ec);
        return {false, L"Не удалось зафиксировать транзакцию: " + reason};
    }
    return {true, L"Файл «" + originalName + L"» прикреплён к заявке №" + std::to_wstring(ticketId) +
                  L" и сохранён как uploads\\" + storedName};
}

Result downloadAttachment(int attachmentId, int ticketId, const User& user, const std::wstring& destinationValue) {
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        return {false, L"Заявка не найдена"};
    }
    if (!canViewTicket(user, ticket)) {
        return {false, L"Нет доступа к этой заявке"};
    }

    sqlite3_stmt* stmt = prepareSql(L"SELECT original_name, stored_name FROM attachments WHERE id = ? AND ticket_id = ?");
    if (stmt == nullptr) {
        return {false, L"Ошибка базы данных: " + g_dbError};
    }
    sqlite3_bind_int(stmt, 1, attachmentId);
    sqlite3_bind_int(stmt, 2, ticketId);
    std::wstring originalName;
    std::wstring storedName;
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        originalName = columnTextW(stmt, 0);
        storedName = columnTextW(stmt, 1);
        found = true;
    }
    sqlite3_finalize(stmt);
    if (!found) {
        return {false, L"Вложение не найдено"};
    }

    std::wstring destText = trimW(destinationValue);
    if (destText.empty()) {
        return {false, L"Путь для сохранения не указан"};
    }

    namespace fs = std::filesystem;
    fs::path source = g_uploadDir / storedName;
    fs::path destination(destText);
    std::error_code ec;
    if (!fs::exists(source, ec) || ec) {
        return {false, L"Файл вложения не найден в папке uploads"};
    }
    if (fs::exists(destination, ec) && !ec) {
        std::error_code eqEc;
        if (fs::equivalent(source, destination, eqEc) && !eqEc) {
            return {false, L"Нельзя сохранить файл поверх исходника в папке uploads"};
        }
    }
    fs::copy_file(source, destination, fs::copy_options::overwrite_existing, ec);
    if (ec) {
        return {false, L"Не удалось сохранить файл в выбранное место"};
    }
    writeLog(user.id, L"Скачивание вложения",
             L"Заявка №" + std::to_wstring(ticketId) + L": файл «" + originalName + L"» -> " + destination.wstring());
    return {true, L"Файл «" + originalName + L"» сохранён: " + destination.wstring()};
}

std::string base64Encode(const std::string& data) {
    static const char* table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    size_t i = 0;
    while (i + 2 < data.size()) {
        unsigned int n = (static_cast<unsigned char>(data[i]) << 16) |
                         (static_cast<unsigned char>(data[i + 1]) << 8) |
                         static_cast<unsigned char>(data[i + 2]);
        out.push_back(table[(n >> 18) & 63]);
        out.push_back(table[(n >> 12) & 63]);
        out.push_back(table[(n >> 6) & 63]);
        out.push_back(table[n & 63]);
        i += 3;
    }
    if (i < data.size()) {
        unsigned int n = static_cast<unsigned char>(data[i]) << 16;
        if (i + 1 < data.size()) {
            n |= static_cast<unsigned char>(data[i + 1]) << 8;
        }
        out.push_back(table[(n >> 18) & 63]);
        out.push_back(table[(n >> 12) & 63]);
        out.push_back(i + 1 < data.size() ? table[(n >> 6) & 63] : '=');
        out.push_back('=');
    }
    return out;
}

std::wstring toBase64W(const std::wstring& text) {
    std::string encoded = base64Encode(toUtf8(text));
    return std::wstring(encoded.begin(), encoded.end());
}

Result runProcessAndWait(const std::wstring& commandLine) {
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    std::vector<wchar_t> command(commandLine.begin(), commandLine.end());
    command.push_back(L'\0');
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &startup, &process)) {
        return {false, L"не удалось запустить powershell.exe"};
    }
    DWORD waitResult = WaitForSingleObject(process.hProcess, 30000);
    if (waitResult == WAIT_TIMEOUT) {
        TerminateProcess(process.hProcess, 1);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return {false, L"SMTP-сервер не ответил за 30 секунд"};
    }
    DWORD exitCode = 0;
    if (!GetExitCodeProcess(process.hProcess, &exitCode)) {
        exitCode = 1;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if (exitCode == 0) {
        return {true, L"отправлено"};
    }
    return {false, L"PowerShell завершился с кодом " + std::to_wstring(exitCode)};
}

Result sendViaSmtpPowerShell(const std::wstring& toEmail, const std::wstring& subject, const std::wstring& body) {
    std::filesystem::path scriptPath = g_appDir / L"data" / L"_send_mail.ps1";
    std::wstring script;
    script += L"$ErrorActionPreference = 'Stop'\r\n";
    script += L"function Dec([string]$s) { [Text.Encoding]::UTF8.GetString([Convert]::FromBase64String($s)) }\r\n";
    script += L"$smtp = Dec '" + toBase64W(g_smtp.server) + L"'\r\n";
    script += L"$port = " + std::to_wstring(g_smtp.port) + L"\r\n";
    script += L"$user = Dec '" + toBase64W(g_smtp.user) + L"'\r\n";
    script += L"$pass = Dec '" + toBase64W(g_smtp.password) + L"'\r\n";
    script += L"$from = Dec '" + toBase64W(g_smtp.from_email) + L"'\r\n";
    script += L"$to = Dec '" + toBase64W(toEmail) + L"'\r\n";
    script += L"$subject = Dec '" + toBase64W(subject) + L"'\r\n";
    script += L"$body = Dec '" + toBase64W(body) + L"'\r\n";
    script += L"try {\r\n";
    script += L"    $params = @{ SmtpServer = $smtp; Port = $port; From = $from; To = $to; Subject = $subject; Body = $body; Encoding = [Text.Encoding]::UTF8; UseSsl = " +
              std::wstring(g_smtp.use_ssl ? L"$true" : L"$false") + L"; ErrorAction = 'Stop' }\r\n";
    script += L"    if ($user -ne '') {\r\n";
    script += L"        $secure = ConvertTo-SecureString $pass -AsPlainText -Force\r\n";
    script += L"        $params.Credential = New-Object System.Management.Automation.PSCredential($user, $secure)\r\n";
    script += L"    }\r\n";
    script += L"    Send-MailMessage @params\r\n";
    script += L"} catch {\r\n";
    script += L"    [Console]::Error.WriteLine($_.Exception.Message)\r\n";
    script += L"    exit 1\r\n";
    script += L"}\r\n";

    std::ofstream out(toUtf8(scriptPath.wstring()), std::ios::binary | std::ios::trunc);
    if (!out) {
        return {false, L"не удалось создать временный скрипт отправки"};
    }
    out << toUtf8(script);
    out.close();
    if (!out) {
        return {false, L"не удалось записать временный скрипт отправки"};
    }

    std::wstring commandLine = L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + scriptPath.wstring() + L"\"";
    Result result = runProcessAndWait(commandLine);
    std::error_code ec;
    std::filesystem::remove(scriptPath, ec);
    return result;
}

Result sendEmailNotification(int ticketId, const std::wstring& toEmailValue, const std::wstring& toName,
                             const std::wstring& subject, const std::wstring& body) {
    std::wstring toEmail = trimW(toEmailValue);
    std::wstring fromEmail = trimW(g_smtp.from_email);
    std::wstring fromName = g_smtp.from_name.empty() ? L"Service Desk" : g_smtp.from_name;
    std::wstring smtpStatus;

    if (!g_smtp.server.empty() && isValidEmail(fromEmail) && isValidEmail(toEmail)) {
        Result sent = sendViaSmtpPowerShell(toEmail, subject, body);
        if (sent.ok) {
            smtpStatus = L"отправлено через SMTP " + g_smtp.server;
        } else {
            smtpStatus = L"ошибка отправки: " + sent.message;
        }
    } else if (!isValidEmail(toEmail)) {
        smtpStatus = L"у получателя не указан корректный Email — реальная отправка пропущена";
    } else if (g_smtp.server.empty()) {
        smtpStatus = L"SMTP не настроен — реальная отправка пропущена";
    } else {
        smtpStatus = L"не заполнены данные отправителя — реальная отправка пропущена";
    }

    std::error_code ec;
    std::filesystem::create_directories(g_emailDir, ec);
    std::wstring stamp = nowString(L"%Y%m%d_%H%M%S");
    std::filesystem::path emailFile;
    int counter = 1;
    while (true) {
        emailFile = g_emailDir / (L"email_" + stamp + L"_t" + std::to_wstring(ticketId) + L"_" +
                                  std::to_wstring(counter) + L".eml");
        ec.clear();
        if (!std::filesystem::exists(emailFile, ec)) {
            break;
        }
        ++counter;
    }

    std::wstring fromHeader = fromEmail.empty() ? L"noreply@servicedesk.local" : fromEmail;
    std::wstring toHeader = toEmail.empty() ? L"(не указан)" : (toName.empty() ? toEmail : toName + L" <" + toEmail + L">");
    std::wstring mailText;
    mailText += L"From: " + fromName + L" <" + fromHeader + L">\r\n";
    mailText += L"To: " + toHeader + L"\r\n";
    mailText += L"Subject: " + subject + L"\r\n";
    mailText += L"Date: " + nowString() + L"\r\n";
    mailText += L"X-Mailer: Service Desk (Win32)\r\n";
    mailText += L"X-SMTP-Status: " + smtpStatus + L"\r\n";
    mailText += L"Content-Type: text/plain; charset=UTF-8\r\n";
    mailText += L"\r\n";
    mailText += body;
    mailText += L"\r\n";

    std::ofstream out(emailFile, std::ios::binary | std::ios::trunc);
    bool fileOk = false;
    if (out) {
        out << toUtf8(mailText);
        out.close();
        fileOk = out.good();
    }
    std::wstring fileName = emailFile.filename().wstring();
    std::wstring logDetails = L"Кому: " + (toEmail.empty() ? std::wstring(L"не указан") : toEmail) +
                              L"; тема: «" + subject + L"»; " + smtpStatus + L"; файл: " +
                              (fileOk ? L"emails\\" + fileName : std::wstring(L"не сохранён"));
    writeLog(0, L"Email-уведомление", logDetails);
    if (!fileOk) {
        return {false, L"письмо не удалось сохранить в emails"};
    }
    return {true, logDetails};
}

enum ControlId {
    IDC_LOGIN_USER = 1001,
    IDC_LOGIN_PASS,
    IDC_LOGIN_BTN,
    IDC_LOGIN_REGISTER,

    IDC_MAIN_TAB = 1100,
    IDC_MAIN_LIST,
    IDC_BTN_CREATE,
    IDC_BTN_OPEN,
    IDC_BTN_ATTACH,
    IDC_BTN_HISTORY,
    IDC_BTN_ADMIN,
    IDC_BTN_REFRESH,
    IDC_BTN_LOGOUT,
    IDC_MAIN_STATUS,
    IDC_BTN_DOWNLOAD,

    IDC_CR_TITLE = 1201,
    IDC_CR_CATEGORY,
    IDC_CR_PRIORITY,
    IDC_CR_DESCRIPTION,
    IDC_CR_CREATE,

    IDC_TK_HEADER = 1301,
    IDC_TK_INFO,
    IDC_TK_TITLE,
    IDC_TK_CATEGORY,
    IDC_TK_PRIORITY,
    IDC_TK_STATUS,
    IDC_TK_ASSIGNEE,
    IDC_TK_DESCRIPTION,
    IDC_TK_ATTACHINFO,
    IDC_TK_SAVE,

    IDC_HIST_LIST = 1401,
    IDC_HIST_CLOSE,

    IDC_ADM_TAB = 1501,
    IDC_ADM_USERS_LIST,
    IDC_ADM_LOGIN,
    IDC_ADM_PASSWORD,
    IDC_ADM_FULLNAME,
    IDC_ADM_ROLE,
    IDC_ADM_ADD_USER,
    IDC_ADM_CHANGE_ROLE,
    IDC_ADM_CATS_LIST,
    IDC_ADM_CAT_NAME,
    IDC_ADM_ADD_CAT,
    IDC_ADM_DELETE_CAT,
    IDC_ADM_LOGS_LIST,
    IDC_ADM_REFRESH_LOGS,
    IDC_ADM_EMAIL,
    IDC_ADM_CHANGE_EMAIL,

    IDC_ADM_SMTP_SERVER = 1520,
    IDC_ADM_SMTP_PORT,
    IDC_ADM_SMTP_USER,
    IDC_ADM_SMTP_PASSWORD,
    IDC_ADM_SMTP_FROM_EMAIL,
    IDC_ADM_SMTP_FROM_NAME,
    IDC_ADM_SMTP_SSL,
    IDC_ADM_SAVE_SMTP,

    IDC_REG_LOGIN = 1601,
    IDC_REG_PASSWORD,
    IDC_REG_FULLNAME,
    IDC_REG_EMAIL,
    IDC_REG_SUBMIT,

    IDC_ATT_LIST = 1651,
    IDC_ATT_DOWNLOAD
};

HINSTANCE g_hInst = nullptr;
HFONT g_font = nullptr;
HFONT g_boldFont = nullptr;
HFONT g_titleFont = nullptr;

User g_currentUser;
std::wstring g_lastNotice;
std::wstring g_pendingNotice;
Ticket g_dialogTicket;
int g_historyTicketId = 0;
bool g_createSucceeded = false;
bool g_ticketChanged = false;
std::vector<TabDef> g_tabs;
std::wstring g_registeredLogin;
int g_attTicketId = 0;
std::vector<Attachment> g_attachments;

HWND g_loginHwnd = nullptr;
HWND g_loginUser = nullptr;
HWND g_loginPass = nullptr;
HWND g_loginBtn = nullptr;
HWND g_loginRegisterBtn = nullptr;
HWND g_regLogin = nullptr;
HWND g_regPassword = nullptr;
HWND g_regFullName = nullptr;
HWND g_regEmail = nullptr;

HWND g_mainHwnd = nullptr;
HWND g_mainTab = nullptr;
HWND g_mainList = nullptr;
HWND g_statusBar = nullptr;
HWND g_btnCreate = nullptr;
HWND g_btnOpen = nullptr;
HWND g_btnAttach = nullptr;
HWND g_btnDownload = nullptr;
HWND g_btnHistory = nullptr;
HWND g_btnAdmin = nullptr;
HWND g_btnRefresh = nullptr;
HWND g_btnLogout = nullptr;

HWND g_crTitle = nullptr;
HWND g_crCategory = nullptr;
HWND g_crPriority = nullptr;
HWND g_crDescription = nullptr;

HWND g_tkTitle = nullptr;
HWND g_tkCategory = nullptr;
HWND g_tkPriority = nullptr;
HWND g_tkStatus = nullptr;
HWND g_tkAssignee = nullptr;
HWND g_tkDescription = nullptr;
HWND g_tkAttachInfo = nullptr;

HWND g_histList = nullptr;
HWND g_attList = nullptr;

HWND g_admTab = nullptr;
HWND g_admUsersList = nullptr;
HWND g_admLogin = nullptr;
HWND g_admPassword = nullptr;
HWND g_admFullName = nullptr;
HWND g_admEmail = nullptr;
HWND g_admRole = nullptr;
HWND g_admCatsList = nullptr;
HWND g_admCatName = nullptr;
HWND g_admLogsList = nullptr;
HWND g_admSmtpServer = nullptr;
HWND g_admSmtpPort = nullptr;
HWND g_admSmtpUser = nullptr;
HWND g_admSmtpPassword = nullptr;
HWND g_admSmtpFromEmail = nullptr;
HWND g_admSmtpFromName = nullptr;
HWND g_admSmtpSsl = nullptr;
std::vector<HWND> g_admPageUsers;
std::vector<HWND> g_admPageCats;
std::vector<HWND> g_admPageLogs;
std::vector<HWND> g_admPageSmtp;

void updateStatusBar();
void refreshTickets();
void enterMainWindow(const User& user);
void doLogout();
void openRegisterDialog(HWND owner);
void openCreateTicketDialog();
void openTicketDialog(int ticketId);
void attachFileToTicket(int ticketId);
void openAttachmentsDialog(int ticketId);
void openHistoryDialog(int ticketId);
void openAdminPanel();

HWND createControl(const wchar_t* className, const wchar_t* text, DWORD style, DWORD exStyle,
                   int x, int y, int width, int height, HWND parent, int id) {
    HWND control = CreateWindowExW(exStyle, className, text, style | WS_CHILD | WS_VISIBLE,
                                   x, y, width, height, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                   g_hInst, nullptr);
    if (control != nullptr) {
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
    }
    return control;
}

void setControlFont(HWND control, HFONT font) {
    if (control != nullptr) {
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
}

std::wstring getControlText(HWND control) {
    int length = GetWindowTextLengthW(control);
    std::wstring text(length + 1, L'\0');
    int copied = GetWindowTextW(control, &text[0], length + 1);
    text.resize(copied);
    return text;
}

void setControlText(HWND control, const std::wstring& text) {
    SetWindowTextW(control, text.c_str());
}

void centerWindow(HWND hwnd) {
    RECT rect;
    GetWindowRect(hwnd, &rect);
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    RECT area;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    int x = area.left + ((area.right - area.left) - width) / 2;
    int y = area.top + ((area.bottom - area.top) - height) / 2;
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

HWND createFixedWindow(const wchar_t* className, const wchar_t* title, DWORD style, DWORD exStyle,
                       int clientWidth, int clientHeight, HWND owner) {
    RECT rect = {0, 0, clientWidth, clientHeight};
    AdjustWindowRectEx(&rect, style, FALSE, exStyle);
    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    return CreateWindowExW(exStyle, className, title, style, CW_USEDEFAULT, CW_USEDEFAULT,
                           width, height, owner, nullptr, g_hInst, nullptr);
}

void addListColumn(HWND list, int index, const wchar_t* title, int width) {
    LVCOLUMNW column{};
    column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    column.pszText = const_cast<LPWSTR>(title);
    column.cx = width;
    column.iSubItem = index;
    ListView_InsertColumn(list, index, &column);
}

void addListRow(HWND list, int row, const std::vector<std::wstring>& values, LPARAM data) {
    LVITEMW item{};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = row;
    item.pszText = const_cast<LPWSTR>(values[0].c_str());
    item.lParam = data;
    ListView_InsertItem(list, &item);
    for (int i = 1; i < static_cast<int>(values.size()); ++i) {
        ListView_SetItemText(list, row, i, const_cast<LPWSTR>(values[i].c_str()));
    }
}

void setupListView(HWND list) {
    DWORD style = LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER;
    SendMessageW(list, LVM_SETEXTENDEDLISTVIEWSTYLE, style, style);
}

void comboAdd(HWND combo, const std::wstring& text, int data) {
    int index = static_cast<int>(SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str())));
    if (index != CB_ERR) {
        SendMessageW(combo, CB_SETITEMDATA, index, data);
    }
}

int comboSelectedData(HWND combo) {
    int index = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
    if (index == CB_ERR) {
        return -1;
    }
    return static_cast<int>(SendMessageW(combo, CB_GETITEMDATA, index, 0));
}

void comboSelectData(HWND combo, int data) {
    int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
    for (int i = 0; i < count; ++i) {
        if (static_cast<int>(SendMessageW(combo, CB_GETITEMDATA, static_cast<WPARAM>(i), 0)) == data) {
            SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(i), 0);
            return;
        }
    }
    SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(-1), 0);
}

int getSelectedData(HWND list) {
    int index = ListView_GetNextItem(list, -1, LVNI_SELECTED);
    if (index < 0) {
        return 0;
    }
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = index;
    if (!ListView_GetItem(list, &item)) {
        return 0;
    }
    return static_cast<int>(item.lParam);
}

void selectListData(HWND list, int data) {
    int count = ListView_GetItemCount(list);
    for (int i = 0; i < count; ++i) {
        LVITEMW item{};
        item.mask = LVIF_PARAM;
        item.iItem = i;
        if (ListView_GetItem(list, &item) && static_cast<int>(item.lParam) == data) {
            ListView_SetItemState(list, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            ListView_EnsureVisible(list, i, FALSE);
            return;
        }
    }
}

void runModal(HWND modal, HWND owner, int defaultButtonId, int focusId) {
    if (owner != nullptr) {
        EnableWindow(owner, FALSE);
    }
    ShowWindow(modal, SW_SHOW);
    UpdateWindow(modal);
    if (focusId != 0) {
        SetFocus(GetDlgItem(modal, focusId));
    }

    MSG msg;
    while (IsWindow(modal)) {
        BOOL result = GetMessageW(&msg, nullptr, 0, 0);
        if (result <= 0) {
            if (result == 0 && msg.message == WM_QUIT) {
                PostQuitMessage(static_cast<int>(msg.wParam));
            }
            break;
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            PostMessageW(modal, WM_CLOSE, 0, 0);
            continue;
        }
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN && defaultButtonId != 0) {
            HWND focus = GetFocus();
            wchar_t className[32] = L"";
            if (focus != nullptr) {
                GetClassNameW(focus, className, 32);
            }
            // enter в однострочном поле нажимает основную кнопку, а в описании пусть делает перенос строки
            if (std::wstring(className) == L"Edit" && (GetWindowLongW(focus, GWL_STYLE) & ES_MULTILINE) == 0) {
                SendMessageW(GetDlgItem(modal, defaultButtonId), BM_CLICK, 0, 0);
                continue;
            }
        }
        if (!IsDialogMessageW(modal, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (owner != nullptr) {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
}

bool registerWindowClass(const wchar_t* className, WNDPROC procedure, UINT style = 0) {
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = style;
    windowClass.lpfnWndProc = procedure;
    windowClass.hInstance = g_hInst;
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    windowClass.lpszClassName = className;
    return RegisterClassExW(&windowClass) != 0;
}

// ---------- окно входа ----------

void tryLogin(HWND hwnd) {
    std::wstring loginName = getControlText(g_loginUser);
    std::wstring password = getControlText(g_loginPass);
    User user;
    Result result = loginUser(loginName, password, user);
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Ошибка входа", MB_OK | MB_ICONERROR);
        setControlText(g_loginPass, L"");
        SetFocus(g_loginPass);
        return;
    }
    enterMainWindow(user);
}

LRESULT CALLBACK loginWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            HWND heading = createControl(L"STATIC", L"Service Desk", SS_LEFT, 0, 32, 20, 386, 42, hwnd, 0);
            setControlFont(heading, g_titleFont);
            createControl(L"STATIC", L"Система учёта заявок — вход в систему", SS_LEFT, 0, 34, 64, 382, 22, hwnd, 0);

            createControl(L"STATIC", L"Логин:", SS_LEFT, 0, 36, 112, 70, 20, hwnd, 0);
            g_loginUser = createControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                        120, 108, 290, 26, hwnd, IDC_LOGIN_USER);
            createControl(L"STATIC", L"Пароль:", SS_LEFT, 0, 36, 150, 70, 20, hwnd, 0);
            g_loginPass = createControl(L"EDIT", L"", WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                        120, 146, 290, 26, hwnd, IDC_LOGIN_PASS);
            g_loginBtn = createControl(L"BUTTON", L"Войти", WS_TABSTOP | BS_DEFPUSHBUTTON, 0,
                                       160, 190, 120, 34, hwnd, IDC_LOGIN_BTN);
            g_loginRegisterBtn = createControl(L"BUTTON", L"Регистрация", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                               292, 190, 128, 34, hwnd, IDC_LOGIN_REGISTER);

            createControl(L"STATIC",
                          L"Тестовый администратор: admin / admin\r\nБаза данных и папка uploads создаются автоматически.",
                          SS_LEFT, 0, 36, 246, 390, 44, hwnd, 0);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_LOGIN_BTN && HIWORD(wParam) == BN_CLICKED) {
                tryLogin(hwnd);
                return 0;
            }
            if (LOWORD(wParam) == IDC_LOGIN_REGISTER && HIWORD(wParam) == BN_CLICKED) {
                openRegisterDialog(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            g_loginHwnd = nullptr;
            PostQuitMessage(0);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

HWND createLoginWindow() {
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    HWND hwnd = createFixedWindow(L"ServiceDeskLogin", L"Service Desk — вход", style, 0, 450, 315, nullptr);
    if (hwnd != nullptr) {
        centerWindow(hwnd);
    }
    return hwnd;
}

// ---------- регистрация ----------

void registerUserOnClick(HWND hwnd) {
    int newUserId = 0;
    Result result = registerUser(getControlText(g_regLogin), getControlText(g_regPassword),
                                 getControlText(g_regFullName), getControlText(g_regEmail), newUserId);
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Регистрация", MB_OK | MB_ICONERROR);
        return;
    }
    g_registeredLogin = trimW(getControlText(g_regLogin));
    MessageBoxW(hwnd, result.message.c_str(), L"Регистрация завершена", MB_OK | MB_ICONINFORMATION);
    DestroyWindow(hwnd);
}

LRESULT CALLBACK registerWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            HWND heading = createControl(L"STATIC", L"Регистрация нового пользователя", SS_LEFT, 0,
                                         24, 16, 430, 24, hwnd, 0);
            setControlFont(heading, g_boldFont);
            createControl(L"STATIC", L"Новый пользователь получит роль «Заявитель».", SS_LEFT, 0,
                          24, 42, 430, 20, hwnd, 0);

            createControl(L"STATIC", L"Логин:", SS_LEFT, 0, 24, 84, 90, 20, hwnd, 0);
            g_regLogin = createControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                       130, 80, 325, 24, hwnd, IDC_REG_LOGIN);
            createControl(L"STATIC", L"Пароль:", SS_LEFT, 0, 24, 118, 90, 20, hwnd, 0);
            g_regPassword = createControl(L"EDIT", L"", WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                          130, 114, 325, 24, hwnd, IDC_REG_PASSWORD);
            createControl(L"STATIC", L"ФИО:", SS_LEFT, 0, 24, 152, 90, 20, hwnd, 0);
            g_regFullName = createControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                          130, 148, 325, 24, hwnd, IDC_REG_FULLNAME);
            createControl(L"STATIC", L"Email:", SS_LEFT, 0, 24, 186, 90, 20, hwnd, 0);
            g_regEmail = createControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                       130, 182, 325, 24, hwnd, IDC_REG_EMAIL);
            createControl(L"STATIC",
                          L"Логин: латиница, 3–50 символов.\r\nПароль: от 4 символов. Email — для уведомлений.",
                          SS_LEFT, 0, 24, 214, 436, 40, hwnd, 0);
            createControl(L"BUTTON", L"Зарегистрироваться", WS_TABSTOP | BS_DEFPUSHBUTTON, 0,
                          130, 274, 180, 34, hwnd, IDC_REG_SUBMIT);
            createControl(L"BUTTON", L"Отмена", WS_TABSTOP | BS_PUSHBUTTON, 0,
                          320, 274, 135, 34, hwnd, IDCANCEL);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_REG_SUBMIT) {
                registerUserOnClick(hwnd);
                return 0;
            }
            if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void openRegisterDialog(HWND owner) {
    g_registeredLogin.clear();
    HWND hwnd = createFixedWindow(L"ServiceDeskRegister", L"Регистрация — Service Desk",
                                  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
                                  WS_EX_DLGMODALFRAME, 480, 325, owner);
    if (hwnd == nullptr) {
        return;
    }
    centerWindow(hwnd);
    runModal(hwnd, owner, IDC_REG_SUBMIT, IDC_REG_LOGIN);
    if (!g_registeredLogin.empty()) {
        setControlText(g_loginUser, g_registeredLogin);
        setControlText(g_loginPass, L"");
        SetFocus(g_loginPass);
        g_registeredLogin.clear();
    }
    if (owner != nullptr) {
        SetForegroundWindow(owner);
    }
}

// ---------- главное окно ----------

void setupTabs(const User& user) {
    if (user.role == ROLE_REQUESTER) {
        g_tabs = {
            {L"Мои заявки", FILTER_ALL},
            {L"Новые", FILTER_NEW},
            {L"В работе", FILTER_IN_PROGRESS},
            {L"На проверке", FILTER_ON_REVIEW},
            {L"Закрытые", FILTER_CLOSED},
            {L"Отклонённые", FILTER_REJECTED}
        };
    } else if (user.role == ROLE_EXECUTOR) {
        g_tabs = {
            {L"Все заявки", FILTER_ALL},
            {L"Назначенные мне", FILTER_ASSIGNED_TO_ME},
            {L"Новые", FILTER_NEW},
            {L"В работе", FILTER_IN_PROGRESS},
            {L"На проверке", FILTER_ON_REVIEW},
            {L"Закрытые", FILTER_CLOSED},
            {L"Отклонённые", FILTER_REJECTED}
        };
    } else {
        g_tabs = {
            {L"Все заявки", FILTER_ALL},
            {L"Новые", FILTER_NEW},
            {L"В работе", FILTER_IN_PROGRESS},
            {L"На проверке", FILTER_ON_REVIEW},
            {L"Закрытые", FILTER_CLOSED},
            {L"Отклонённые", FILTER_REJECTED}
        };
    }

    TabCtrl_DeleteAllItems(g_mainTab);
    for (int i = 0; i < static_cast<int>(g_tabs.size()); ++i) {
        TCITEMW item{};
        item.mask = TCIF_TEXT;
        item.pszText = const_cast<LPWSTR>(g_tabs[i].title);
        TabCtrl_InsertItem(g_mainTab, i, &item);
    }
    TabCtrl_SetCurSel(g_mainTab, 0);
}

void updateStatusBar() {
    if (g_statusBar == nullptr || g_mainHwnd == nullptr) {
        return;
    }
    RECT rect;
    GetClientRect(g_mainHwnd, &rect);
    int parts[3] = {rect.right / 3, rect.right * 2 / 3, -1};
    SendMessageW(g_statusBar, SB_SETPARTS, 3, reinterpret_cast<LPARAM>(parts));

    std::wstring userText = L" " + g_currentUser.full_name + L" (" + roleName(g_currentUser.role) + L")";
    SendMessageW(g_statusBar, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(userText.c_str()));

    int count = g_mainList ? ListView_GetItemCount(g_mainList) : 0;
    std::wstring countText = L" Заявок в списке: " + std::to_wstring(count);
    SendMessageW(g_statusBar, SB_SETTEXTW, 1, reinterpret_cast<LPARAM>(countText.c_str()));

    std::wstring notice = g_lastNotice.empty() ? L" Готово" : L" " + g_lastNotice;
    SendMessageW(g_statusBar, SB_SETTEXTW, 2, reinterpret_cast<LPARAM>(notice.c_str()));
}

void layoutMain(HWND hwnd) {
    if (g_mainTab == nullptr || g_mainList == nullptr || g_statusBar == nullptr) {
        return;
    }
    SendMessageW(g_statusBar, WM_SIZE, 0, 0);
    RECT statusRect;
    GetWindowRect(g_statusBar, &statusRect);
    int statusHeight = statusRect.bottom - statusRect.top;

    RECT client;
    GetClientRect(hwnd, &client);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    if (width <= 0 || height <= 0) {
        return;
    }

    int margin = 12;
    int buttonHeight = 34;
    int buttonY = height - statusHeight - buttonHeight - 10;
    int tabX = margin;
    int tabY = margin;
    int tabWidth = width - margin * 2;
    int tabHeight = buttonY - tabY - 10;
    MoveWindow(g_mainTab, tabX, tabY, tabWidth, tabHeight, TRUE);

    MoveWindow(g_mainList, tabX + 8, tabY + 28, tabWidth - 16, tabHeight - 36, TRUE);
    SetWindowPos(g_mainList, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    struct ButtonInfo {
        HWND hwnd;
        int width;
    };
    ButtonInfo buttons[] = {
        {g_btnCreate, 135}, {g_btnOpen, 195}, {g_btnAttach, 145}, {g_btnDownload, 150},
        {g_btnHistory, 150}, {g_btnAdmin, 130}, {g_btnRefresh, 95}, {g_btnLogout, 85}
    };
    int x = margin;
    for (const ButtonInfo& button : buttons) {
        MoveWindow(button.hwnd, x, buttonY, button.width, buttonHeight, TRUE);
        x += button.width + 6;
    }
    updateStatusBar();
}

void refreshTickets() {
    if (g_mainList == nullptr || g_mainTab == nullptr) {
        return;
    }
    int previousId = getSelectedData(g_mainList);
    int tab = TabCtrl_GetCurSel(g_mainTab);
    if (tab < 0 || tab >= static_cast<int>(g_tabs.size())) {
        tab = 0;
    }
    std::vector<Ticket> tickets = loadTickets(g_currentUser, g_tabs[tab].filter);

    SendMessageW(g_mainList, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_mainList);
    for (int i = 0; i < static_cast<int>(tickets.size()); ++i) {
        const Ticket& ticket = tickets[i];
        std::vector<std::wstring> values = {
            std::to_wstring(ticket.id),
            ticket.title,
            ticket.category_name,
            priorityName(ticket.priority),
            statusName(ticket.status),
            ticket.author_name,
            ticket.assignee_name.empty() ? L"Не назначен" : ticket.assignee_name,
            ticket.updated_at
        };
        addListRow(g_mainList, i, values, ticket.id);
    }
    SendMessageW(g_mainList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_mainList, nullptr, TRUE);
    if (previousId != 0) {
        selectListData(g_mainList, previousId);
    }
    updateStatusBar();
}

void enterMainWindow(const User& user) {
    g_currentUser = user;
    g_pendingNotice.clear();
    g_lastNotice = L"Вход выполнен: " + user.full_name + L" (" + roleName(user.role) + L")";
    setControlText(g_loginUser, L"");
    setControlText(g_loginPass, L"");

    ShowWindow(g_loginHwnd, SW_HIDE);
    setupTabs(user);
    EnableWindow(g_btnAdmin, user.role == ROLE_ADMIN);

    std::wstring title = L"Service Desk — " + user.full_name + L" (" + roleName(user.role) + L")";
    SetWindowTextW(g_mainHwnd, title.c_str());
    ShowWindow(g_mainHwnd, SW_SHOW);
    layoutMain(g_mainHwnd);
    UpdateWindow(g_mainHwnd);
    refreshTickets();
    SetForegroundWindow(g_mainHwnd);
    SetFocus(g_mainList);
}

void doLogout() {
    writeLog(g_currentUser.id, L"Выход из системы", L"Пользователь " + g_currentUser.login + L" вышел из системы");
    g_currentUser = User{};
    g_lastNotice.clear();
    ShowWindow(g_mainHwnd, SW_HIDE);
    setControlText(g_loginUser, L"");
    setControlText(g_loginPass, L"");
    ShowWindow(g_loginHwnd, SW_SHOW);
    SetForegroundWindow(g_loginHwnd);
    SetFocus(g_loginUser);
}

LRESULT CALLBACK mainWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            g_mainTab = createControl(WC_TABCONTROLW, L"", WS_TABSTOP | TCS_FIXEDWIDTH | WS_CLIPSIBLINGS, 0,
                                      12, 12, 1000, 500, hwnd, IDC_MAIN_TAB);
            TabCtrl_SetItemSize(g_mainTab, 138, 26);

            g_mainList = createControl(WC_LISTVIEWW, L"",
                                       WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER | WS_CLIPSIBLINGS,
                                       WS_EX_CLIENTEDGE, 20, 40, 984, 464, hwnd, IDC_MAIN_LIST);
            setupListView(g_mainList);
            addListColumn(g_mainList, 0, L"ID", 45);
            addListColumn(g_mainList, 1, L"Тема", 245);
            addListColumn(g_mainList, 2, L"Категория", 170);
            addListColumn(g_mainList, 3, L"Приоритет", 92);
            addListColumn(g_mainList, 4, L"Статус", 102);
            addListColumn(g_mainList, 5, L"Заявитель", 140);
            addListColumn(g_mainList, 6, L"Исполнитель", 140);
            addListColumn(g_mainList, 7, L"Дата", 150);
            // вкладки при создании оказываются выше списка и перекрывают его, поэтому поднимаем список наверх
            SetWindowPos(g_mainList, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

            g_btnCreate = createControl(L"BUTTON", L"Создать заявку", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                        12, 600, 150, 34, hwnd, IDC_BTN_CREATE);
            g_btnOpen = createControl(L"BUTTON", L"Открыть / Изменить статус", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                      170, 600, 190, 34, hwnd, IDC_BTN_OPEN);
            g_btnAttach = createControl(L"BUTTON", L"Прикрепить файл", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                        368, 600, 150, 34, hwnd, IDC_BTN_ATTACH);
            g_btnDownload = createControl(L"BUTTON", L"Скачать вложение", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                          525, 600, 150, 34, hwnd, IDC_BTN_DOWNLOAD);
            g_btnHistory = createControl(L"BUTTON", L"История изменений", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                         526, 600, 160, 34, hwnd, IDC_BTN_HISTORY);
            g_btnAdmin = createControl(L"BUTTON", L"Админ-панель", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                       694, 600, 140, 34, hwnd, IDC_BTN_ADMIN);
            g_btnRefresh = createControl(L"BUTTON", L"Обновить", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                         842, 600, 100, 34, hwnd, IDC_BTN_REFRESH);
            g_btnLogout = createControl(L"BUTTON", L"Выйти", WS_TABSTOP | BS_PUSHBUTTON, 0,
                                        950, 600, 110, 34, hwnd, IDC_BTN_LOGOUT);
            EnableWindow(g_btnAdmin, FALSE);

            g_statusBar = CreateWindowExW(0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                                          0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_MAIN_STATUS)),
                                          g_hInst, nullptr);
            if (g_statusBar != nullptr) {
                SendMessageW(g_statusBar, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
            }
            return 0;
        }
        case WM_SIZE:
            layoutMain(hwnd);
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* info = reinterpret_cast<MINMAXINFO*>(lParam);
            info->ptMinTrackSize.x = 1170;
            info->ptMinTrackSize.y = 600;
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_BTN_CREATE) {
                openCreateTicketDialog();
                return 0;
            }
            if (id == IDC_BTN_OPEN) {
                int ticketId = getSelectedData(g_mainList);
                if (ticketId == 0) {
                    MessageBoxW(hwnd, L"Сначала выберите заявку в таблице.", L"Service Desk", MB_OK | MB_ICONINFORMATION);
                } else {
                    openTicketDialog(ticketId);
                }
                return 0;
            }
            if (id == IDC_BTN_ATTACH) {
                int ticketId = getSelectedData(g_mainList);
                if (ticketId == 0) {
                    MessageBoxW(hwnd, L"Сначала выберите заявку в таблице.", L"Service Desk", MB_OK | MB_ICONINFORMATION);
                } else {
                    attachFileToTicket(ticketId);
                }
                return 0;
            }
            if (id == IDC_BTN_DOWNLOAD) {
                int ticketId = getSelectedData(g_mainList);
                if (ticketId == 0) {
                    MessageBoxW(hwnd, L"Сначала выберите заявку в таблице.", L"Service Desk", MB_OK | MB_ICONINFORMATION);
                } else {
                    openAttachmentsDialog(ticketId);
                }
                return 0;
            }
            if (id == IDC_BTN_HISTORY) {
                int ticketId = getSelectedData(g_mainList);
                if (ticketId == 0) {
                    MessageBoxW(hwnd, L"Сначала выберите заявку в таблице.", L"Service Desk", MB_OK | MB_ICONINFORMATION);
                } else {
                    openHistoryDialog(ticketId);
                }
                return 0;
            }
            if (id == IDC_BTN_ADMIN) {
                if (g_currentUser.role == ROLE_ADMIN) {
                    openAdminPanel();
                }
                return 0;
            }
            if (id == IDC_BTN_REFRESH) {
                refreshTickets();
                return 0;
            }
            if (id == IDC_BTN_LOGOUT) {
                doLogout();
                return 0;
            }
            break;
        }
        case WM_NOTIFY: {
            NMHDR* header = reinterpret_cast<NMHDR*>(lParam);
            if (header->idFrom == IDC_MAIN_TAB && header->code == TCN_SELCHANGE) {
                refreshTickets();
                return 0;
            }
            if (header->idFrom == IDC_MAIN_LIST) {
                if (header->code == NM_DBLCLK || header->code == NM_RETURN) {
                    int ticketId = getSelectedData(g_mainList);
                    if (ticketId != 0) {
                        openTicketDialog(ticketId);
                    }
                    return 0;
                }
            }
            break;
        }
        case WM_CLOSE:
            writeLog(g_currentUser.id, L"Завершение работы",
                     L"Пользователь " + g_currentUser.login + L" закрыл программу");
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            g_mainHwnd = nullptr;
            PostQuitMessage(0);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

HWND createMainWindow() {
    return CreateWindowExW(0, L"ServiceDeskMain", L"Service Desk",
                           WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                           CW_USEDEFAULT, CW_USEDEFAULT, 1220, 720,
                           nullptr, nullptr, g_hInst, nullptr);
}

// ---------- создание заявки ----------

void createTicketOnClick(HWND hwnd) {
    std::wstring title = getControlText(g_crTitle);
    std::wstring description = getControlText(g_crDescription);
    int categoryId = comboSelectedData(g_crCategory);
    int priority = comboSelectedData(g_crPriority);
    if (categoryId <= 0) {
        MessageBoxW(hwnd, L"Выберите категорию из списка.", L"Создание заявки", MB_OK | MB_ICONWARNING);
        return;
    }
    if (priority <= 0) {
        priority = PRIORITY_MEDIUM;
    }

    int newTicketId = 0;
    Result result = createTicket(g_currentUser, title, description, categoryId, priority, newTicketId);
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Не удалось создать заявку", MB_OK | MB_ICONERROR);
        return;
    }
    g_lastNotice = L"Заявка №" + std::to_wstring(newTicketId) + L" создана";
    g_createSucceeded = true;
    DestroyWindow(hwnd);
}

LRESULT CALLBACK createDialogWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            createControl(L"STATIC", L"Тема:", SS_LEFT, 0, 20, 24, 80, 20, hwnd, 0);
            g_crTitle = createControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                      100, 20, 440, 24, hwnd, IDC_CR_TITLE);
            createControl(L"STATIC", L"Категория:", SS_LEFT, 0, 20, 60, 80, 20, hwnd, 0);
            g_crCategory = createControl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                                         100, 56, 230, 200, hwnd, IDC_CR_CATEGORY);
            createControl(L"STATIC", L"Приоритет:", SS_LEFT, 0, 350, 60, 80, 20, hwnd, 0);
            g_crPriority = createControl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                                         440, 56, 100, 200, hwnd, IDC_CR_PRIORITY);
            createControl(L"STATIC", L"Описание:", SS_LEFT, 0, 20, 98, 80, 20, hwnd, 0);
            g_crDescription = createControl(L"EDIT", L"",
                                            WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                            WS_EX_CLIENTEDGE, 100, 94, 440, 240, hwnd, IDC_CR_DESCRIPTION);
            createControl(L"STATIC", L"Тема 3–150 символов, описание 5–5000 символов.", SS_LEFT, 0,
                          100, 342, 440, 20, hwnd, 0);
            createControl(L"BUTTON", L"Создать", WS_TABSTOP | BS_DEFPUSHBUTTON, 0,
                          330, 376, 100, 32, hwnd, IDC_CR_CREATE);
            createControl(L"BUTTON", L"Отмена", WS_TABSTOP | BS_PUSHBUTTON, 0,
                          440, 376, 100, 32, hwnd, IDCANCEL);

            std::vector<Category> categories = loadCategories();
            for (const Category& category : categories) {
                comboAdd(g_crCategory, category.name, category.id);
            }
            if (!categories.empty()) {
                SendMessageW(g_crCategory, CB_SETCURSEL, 0, 0);
            }
            comboAdd(g_crPriority, priorityName(PRIORITY_LOW), PRIORITY_LOW);
            comboAdd(g_crPriority, priorityName(PRIORITY_MEDIUM), PRIORITY_MEDIUM);
            comboAdd(g_crPriority, priorityName(PRIORITY_HIGH), PRIORITY_HIGH);
            comboAdd(g_crPriority, priorityName(PRIORITY_CRITICAL), PRIORITY_CRITICAL);
            comboSelectData(g_crPriority, PRIORITY_MEDIUM);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_CR_CREATE) {
                createTicketOnClick(hwnd);
                return 0;
            }
            if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void openCreateTicketDialog() {
    g_createSucceeded = false;
    HWND hwnd = createFixedWindow(L"ServiceDeskCreate", L"Создание заявки",
                                  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
                                  WS_EX_DLGMODALFRAME, 560, 430, g_mainHwnd);
    if (hwnd == nullptr) {
        return;
    }
    centerWindow(hwnd);
    runModal(hwnd, g_mainHwnd, IDC_CR_CREATE, IDC_CR_TITLE);
    if (g_createSucceeded) {
        refreshTickets();
    }
    SetFocus(g_mainList);
}

// ---------- карточка заявки и смена статуса ----------

void populateTicketDialog() {
    const Ticket& ticket = g_dialogTicket;
    setControlText(g_tkTitle, ticket.title);
    setControlText(g_tkDescription, ticket.description);

    std::vector<Category> categories = loadCategories();
    for (const Category& category : categories) {
        comboAdd(g_tkCategory, category.name, category.id);
    }
    comboSelectData(g_tkCategory, ticket.category_id);

    comboAdd(g_tkPriority, priorityName(PRIORITY_LOW), PRIORITY_LOW);
    comboAdd(g_tkPriority, priorityName(PRIORITY_MEDIUM), PRIORITY_MEDIUM);
    comboAdd(g_tkPriority, priorityName(PRIORITY_HIGH), PRIORITY_HIGH);
    comboAdd(g_tkPriority, priorityName(PRIORITY_CRITICAL), PRIORITY_CRITICAL);
    comboSelectData(g_tkPriority, ticket.priority);

    comboAdd(g_tkStatus, statusName(ticket.status), ticket.status);
    for (int status = STATUS_NEW; status <= STATUS_REJECTED; ++status) {
        if (status != ticket.status && isTransitionAllowed(ticket.status, status)) {
            comboAdd(g_tkStatus, statusName(status), status);
        }
    }
    comboSelectData(g_tkStatus, ticket.status);
    EnableWindow(g_tkStatus, SendMessageW(g_tkStatus, CB_GETCOUNT, 0, 0) > 1);

    std::vector<User> executors = loadExecutors();
    if (g_currentUser.role == ROLE_ADMIN) {
        if (ticket.assignee_id == 0) {
            comboAdd(g_tkAssignee, L"— не назначен —", 0);
        }
        bool currentFound = false;
        for (const User& executor : executors) {
            comboAdd(g_tkAssignee, executor.full_name + L" (" + executor.login + L")", executor.id);
            if (executor.id == ticket.assignee_id) {
                currentFound = true;
            }
        }
        if (ticket.assignee_id != 0 && !currentFound) {
            comboAdd(g_tkAssignee, ticket.assignee_name + L" (не исполнитель)", ticket.assignee_id);
        }
        comboSelectData(g_tkAssignee, ticket.assignee_id);
        EnableWindow(g_tkAssignee, !isTerminalStatus(ticket.status));
    } else {
        comboAdd(g_tkAssignee, ticket.assignee_id == 0 ? L"Не назначен" : ticket.assignee_name, ticket.assignee_id);
        SendMessageW(g_tkAssignee, CB_SETCURSEL, 0, 0);
        EnableWindow(g_tkAssignee, FALSE);
    }

    BOOL canEdit = canEditTicket(g_currentUser, ticket) ? TRUE : FALSE;
    EnableWindow(g_tkTitle, canEdit);
    EnableWindow(g_tkDescription, canEdit);
    EnableWindow(g_tkCategory, canEdit);
    EnableWindow(g_tkPriority, canEdit);

    std::vector<Attachment> files = loadAttachments(ticket.id);
    std::wstring attachInfo = L"Вложений: " + std::to_wstring(files.size()) +
                              L". Кнопки «Прикрепить файл» и «Скачать вложение» находятся на главном окне.";
    setControlText(g_tkAttachInfo, attachInfo);
}

void saveTicketOnClick(HWND hwnd) {
    Ticket original = g_dialogTicket;
    std::wstring title = trimW(getControlText(g_tkTitle));
    std::wstring description = trimW(getControlText(g_tkDescription));
    int categoryId = comboSelectedData(g_tkCategory);
    int priority = comboSelectedData(g_tkPriority);
    int newStatus = comboSelectedData(g_tkStatus);
    int newAssigneeId = comboSelectedData(g_tkAssignee);

    if (categoryId <= 0) {
        MessageBoxW(hwnd, L"Выберите категорию из списка.", L"Заявка", MB_OK | MB_ICONWARNING);
        return;
    }
    if (priority < PRIORITY_LOW || priority > PRIORITY_CRITICAL) {
        MessageBoxW(hwnd, L"Выберите приоритет из списка.", L"Заявка", MB_OK | MB_ICONWARNING);
        return;
    }
    if (newStatus < STATUS_NEW || newStatus > STATUS_REJECTED) {
        MessageBoxW(hwnd, L"Выберите статус из списка.", L"Заявка", MB_OK | MB_ICONWARNING);
        return;
    }

    bool fieldsChanged = title != original.title || description != original.description ||
                         categoryId != original.category_id || priority != original.priority;
    bool assigneeChanged = g_currentUser.role == ROLE_ADMIN && newAssigneeId != original.assignee_id;
    bool statusChanged = newStatus != original.status;

    if (!fieldsChanged && !assigneeChanged && !statusChanged) {
        DestroyWindow(hwnd);
        return;
    }

    if (fieldsChanged && !canEditTicket(g_currentUser, original)) {
        MessageBoxW(hwnd, L"Недостаточно прав для редактирования полей этой заявки.", L"Заявка", MB_OK | MB_ICONWARNING);
        return;
    }
    if (assigneeChanged) {
        if (newAssigneeId <= 0) {
            MessageBoxW(hwnd, L"Выберите исполнителя из списка.", L"Заявка", MB_OK | MB_ICONWARNING);
            return;
        }
        if (isTerminalStatus(original.status)) {
            MessageBoxW(hwnd, L"Нельзя менять исполнителя у закрытой или отклонённой заявки.", L"Заявка", MB_OK | MB_ICONWARNING);
            return;
        }
    }
    if (statusChanged) {
        // проверяем переход с учётом нового исполнителя, чтобы можно было назначить и сразу взять в работу
        Ticket preview = original;
        if (assigneeChanged) {
            preview.assignee_id = newAssigneeId;
        }
        if (!isTransitionAllowed(original.status, newStatus) || !canChangeTicketStatus(g_currentUser, preview, newStatus)) {
            std::wstring reason = transitionDeniedReason(g_currentUser, preview, newStatus);
            MessageBoxW(hwnd, reason.c_str(), L"Смена статуса невозможна", MB_OK | MB_ICONWARNING);
            return;
        }
    }

    bool anyChanged = false;
    if (fieldsChanged) {
        Result result = updateTicket(original.id, g_currentUser, title, description, categoryId, priority);
        if (!result.ok) {
            MessageBoxW(hwnd, result.message.c_str(), L"Ошибка сохранения", MB_OK | MB_ICONERROR);
            return;
        }
        if (result.message != L"Изменений нет") {
            anyChanged = true;
            g_ticketChanged = true;
        }
    }
    if (assigneeChanged) {
        Result result = assignTicket(original.id, g_currentUser, newAssigneeId);
        if (!result.ok) {
            MessageBoxW(hwnd, result.message.c_str(), L"Ошибка назначения", MB_OK | MB_ICONERROR);
            return;
        }
        anyChanged = true;
        g_ticketChanged = true;
    }
    if (statusChanged) {
        Result result = changeStatus(original.id, g_currentUser, newStatus);
        if (!result.ok) {
            MessageBoxW(hwnd, result.message.c_str(), L"Ошибка смены статуса", MB_OK | MB_ICONERROR);
            return;
        }
        anyChanged = true;
        g_ticketChanged = true;
    }

    if (!anyChanged) {
        DestroyWindow(hwnd);
        return;
    }

    Ticket updated;
    getTicket(original.id, updated);
    bool autoAssigned = !assigneeChanged && statusChanged &&
                        updated.assignee_id != original.assignee_id && updated.assignee_id != 0;

    if (assigneeChanged || autoAssigned) {
        std::wstring subject = L"Заявка №" + std::to_wstring(updated.id) + L": вы назначены исполнителем";
        std::wstring body = L"Здравствуйте, " + updated.assignee_name + L"!\r\n\r\n" +
                            L"Вам назначена заявка №" + std::to_wstring(updated.id) + L" «" + updated.title + L"».\r\n" +
                            L"Категория: " + updated.category_name + L". Приоритет: " + priorityName(updated.priority) + L".\r\n" +
                            L"Заявитель: " + updated.author_name + L".\r\n" +
                            L"Назначил(а): " + g_currentUser.full_name + L" (" + roleName(g_currentUser.role) + L").\r\n\r\n" +
                            L"-- \r\nService Desk\r\n";
        sendEmailNotification(updated.id, updated.assignee_email, updated.assignee_name, subject, body);
    }
    if (statusChanged) {
        std::wstring toEmail = updated.author_email;
        std::wstring toName = updated.author_name;
        if (toEmail.empty() && updated.assignee_id != 0) {
            toEmail = updated.assignee_email;
            toName = updated.assignee_name;
        }
        std::wstring subject = L"Заявка №" + std::to_wstring(updated.id) + L": статус изменён на «" +
                               statusName(updated.status) + L"»";
        std::wstring body = L"Здравствуйте, " + toName + L"!\r\n\r\n" +
                            L"Статус заявки №" + std::to_wstring(updated.id) + L" «" + updated.title + L"» изменён: " +
                            statusName(original.status) + L" -> " + statusName(updated.status) + L".\r\n" +
                            L"Кто изменил: " + g_currentUser.full_name + L" (" + roleName(g_currentUser.role) + L").\r\n" +
                            L"Категория: " + updated.category_name + L". Приоритет: " + priorityName(updated.priority) + L".\r\n\r\n" +
                            L"-- \r\nService Desk\r\n";
        sendEmailNotification(updated.id, toEmail, toName, subject, body);
    }

    std::wstring popup;
    if (assigneeChanged) {
        popup += L"Назначен исполнитель: " + updated.assignee_name + L" (заявка №" +
                 std::to_wstring(original.id) + L").\r\n";
    } else if (autoAssigned) {
        popup += L"Исполнитель назначен автоматически: " + updated.assignee_name + L" (заявка №" +
                 std::to_wstring(original.id) + L").\r\n";
    }
    if (statusChanged) {
        popup += L"Статус заявки №" + std::to_wstring(original.id) + L" изменён: " +
                 statusName(original.status) + L" -> " + statusName(updated.status) + L".";
    }
    if (!popup.empty()) {
        g_pendingNotice = popup;
    } else {
        g_lastNotice = L"Изменения по заявке №" + std::to_wstring(original.id) + L" сохранены";
    }
    DestroyWindow(hwnd);
}

LRESULT CALLBACK ticketDialogWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            const Ticket& ticket = g_dialogTicket;
            HWND header = createControl(L"STATIC", (L"Заявка №" + std::to_wstring(ticket.id)).c_str(),
                                        SS_LEFT, 0, 20, 14, 400, 24, hwnd, IDC_TK_HEADER);
            setControlFont(header, g_boldFont);
            std::wstring info = L"Автор: " + ticket.author_name + L"  |  Создана: " + ticket.created_at +
                                L"  |  Обновлена: " + ticket.updated_at;
            createControl(L"STATIC", info.c_str(), SS_LEFT | SS_ENDELLIPSIS, 0, 20, 42, 680, 20, hwnd, IDC_TK_INFO);

            createControl(L"STATIC", L"Тема:", SS_LEFT, 0, 20, 80, 90, 20, hwnd, 0);
            g_tkTitle = createControl(L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                      120, 76, 580, 24, hwnd, IDC_TK_TITLE);
            createControl(L"STATIC", L"Категория:", SS_LEFT, 0, 20, 114, 90, 20, hwnd, 0);
            g_tkCategory = createControl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                                         120, 110, 260, 200, hwnd, IDC_TK_CATEGORY);
            createControl(L"STATIC", L"Приоритет:", SS_LEFT, 0, 400, 114, 85, 20, hwnd, 0);
            g_tkPriority = createControl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                                         490, 110, 150, 200, hwnd, IDC_TK_PRIORITY);
            createControl(L"STATIC", L"Статус:", SS_LEFT, 0, 20, 150, 90, 20, hwnd, 0);
            g_tkStatus = createControl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                                       120, 146, 260, 200, hwnd, IDC_TK_STATUS);
            createControl(L"STATIC", L"Исполнитель:", SS_LEFT, 0, 400, 150, 95, 20, hwnd, 0);
            g_tkAssignee = createControl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                                         505, 146, 195, 200, hwnd, IDC_TK_ASSIGNEE);
            createControl(L"STATIC", L"Жизненный цикл: Новая -> В работе -> На проверке -> Закрыта / Отклонена.",
                          SS_LEFT, 0, 120, 178, 580, 20, hwnd, 0);

            createControl(L"STATIC", L"Описание:", SS_LEFT, 0, 20, 210, 90, 20, hwnd, 0);
            g_tkDescription = createControl(L"EDIT", L"",
                                            WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                            WS_EX_CLIENTEDGE, 120, 206, 580, 290, hwnd, IDC_TK_DESCRIPTION);
            g_tkAttachInfo = createControl(L"STATIC", L"", SS_LEFT, 0, 20, 510, 680, 20, hwnd, IDC_TK_ATTACHINFO);

            createControl(L"BUTTON", L"Сохранить", WS_TABSTOP | BS_DEFPUSHBUTTON, 0,
                          480, 566, 110, 34, hwnd, IDC_TK_SAVE);
            createControl(L"BUTTON", L"Отмена", WS_TABSTOP | BS_PUSHBUTTON, 0,
                          600, 566, 100, 34, hwnd, IDCANCEL);

            populateTicketDialog();
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_TK_SAVE) {
                saveTicketOnClick(hwnd);
                return 0;
            }
            if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void openTicketDialog(int ticketId) {
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        MessageBoxW(g_mainHwnd, L"Заявка не найдена.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    if (!canViewTicket(g_currentUser, ticket)) {
        MessageBoxW(g_mainHwnd, L"У вас нет доступа к этой заявке.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }

    g_dialogTicket = ticket;
    g_ticketChanged = false;
    g_pendingNotice.clear();
    std::wstring title = L"Заявка №" + std::to_wstring(ticketId) + L" — просмотр и изменение";
    HWND hwnd = createFixedWindow(L"ServiceDeskTicket", title.c_str(),
                                  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
                                  WS_EX_DLGMODALFRAME, 720, 620, g_mainHwnd);
    if (hwnd == nullptr) {
        return;
    }
    centerWindow(hwnd);
    runModal(hwnd, g_mainHwnd, IDC_TK_SAVE, IDC_TK_TITLE);

    if (g_ticketChanged) {
        refreshTickets();
    }
    if (!g_pendingNotice.empty()) {
        std::wstring statusLine = g_pendingNotice;
        for (wchar_t& c : statusLine) {
            if (c == L'\r' || c == L'\n') {
                c = L' ';
            }
        }
        g_lastNotice = trimW(statusLine);
        updateStatusBar();
        std::wstring popup = g_pendingNotice;
        g_pendingNotice.clear();
        MessageBoxW(g_mainHwnd, popup.c_str(), L"Уведомление", MB_OK | MB_ICONINFORMATION);
    }
    SetFocus(g_mainList);
}

// ---------- вложение файла ----------

void attachFileToTicket(int ticketId) {
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        MessageBoxW(g_mainHwnd, L"Заявка не найдена.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    if (!canViewTicket(g_currentUser, ticket)) {
        MessageBoxW(g_mainHwnd, L"У вас нет доступа к этой заявке.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    if (isTerminalStatus(ticket.status)) {
        MessageBoxW(g_mainHwnd, L"Нельзя прикреплять файлы к закрытой или отклонённой заявке.",
                    L"Прикрепление файла", MB_OK | MB_ICONWARNING);
        return;
    }

    wchar_t filePath[4096] = L"";
    const wchar_t filter[] =
        L"Допустимые файлы (*.pdf;*.png;*.jpg;*.jpeg;*.txt;*.docx;*.xlsx)\0"
        L"*.pdf;*.png;*.jpg;*.jpeg;*.txt;*.docx;*.xlsx\0"
        L"Все файлы (*.*)\0*.*\0";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = g_mainHwnd;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = filePath;
    dialog.nMaxFile = 4096;
    dialog.lpstrTitle = L"Выберите файл для прикрепления к заявке";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialog)) {
        return;
    }

    Result result = attachFile(ticketId, g_currentUser, filePath);
    if (!result.ok) {
        MessageBoxW(g_mainHwnd, result.message.c_str(), L"Ошибка прикрепления файла", MB_OK | MB_ICONERROR);
        return;
    }
    g_lastNotice = L"Файл прикреплён к заявке №" + std::to_wstring(ticketId);
    refreshTickets();
    MessageBoxW(g_mainHwnd, result.message.c_str(), L"Файл прикреплён", MB_OK | MB_ICONINFORMATION);
    SetFocus(g_mainList);
}

// ---------- скачивание вложений ----------

void downloadSelectedAttachment(HWND hwnd) {
    int attachmentId = getSelectedData(g_attList);
    if (attachmentId == 0) {
        MessageBoxW(hwnd, L"Выберите вложение в таблице.", L"Скачивание вложения", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const Attachment* selected = nullptr;
    for (const Attachment& file : g_attachments) {
        if (file.id == attachmentId) {
            selected = &file;
            break;
        }
    }
    if (selected == nullptr) {
        return;
    }

    wchar_t filePath[4096] = L"";
    std::wstring defaultName = selected->original_name;
    if (defaultName.size() > 4000) {
        defaultName.resize(4000);
    }
    std::copy(defaultName.begin(), defaultName.end(), filePath);
    filePath[defaultName.size()] = L'\0';

    const wchar_t filter[] = L"Все файлы (*.*)\0*.*\0";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = hwnd;
    dialog.lpstrFilter = filter;
    dialog.lpstrFile = filePath;
    dialog.nMaxFile = 4096;
    dialog.lpstrTitle = L"Сохранить вложение на диск";
    dialog.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_EXPLORER | OFN_NOCHANGEDIR;
    if (!GetSaveFileNameW(&dialog)) {
        return;
    }

    Result result = downloadAttachment(selected->id, g_attTicketId, g_currentUser, filePath);
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Ошибка скачивания", MB_OK | MB_ICONERROR);
        return;
    }
    g_lastNotice = L"Файл «" + selected->original_name + L"» скачан";
    MessageBoxW(hwnd, result.message.c_str(), L"Файл сохранён", MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK attachmentsWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            g_attList = createControl(WC_LISTVIEWW, L"",
                                      WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER,
                                      WS_EX_CLIENTEDGE, 15, 15, 790, 320, hwnd, IDC_ATT_LIST);
            setupListView(g_attList);
            addListColumn(g_attList, 0, L"ID", 45);
            addListColumn(g_attList, 1, L"Файл", 290);
            addListColumn(g_attList, 2, L"Размер", 85);
            addListColumn(g_attList, 3, L"Загрузил", 180);
            addListColumn(g_attList, 4, L"Дата", 165);

            g_attachments = loadAttachments(g_attTicketId);
            for (int i = 0; i < static_cast<int>(g_attachments.size()); ++i) {
                const Attachment& file = g_attachments[i];
                std::vector<std::wstring> values = {
                    std::to_wstring(file.id), file.original_name, formatBytes(file.file_size),
                    file.uploaded_by_name, file.uploaded_at
                };
                addListRow(g_attList, i, values, file.id);
            }
            createControl(L"BUTTON", L"Скачать выбранное", WS_TABSTOP | BS_DEFPUSHBUTTON, 0,
                          15, 350, 175, 34, hwnd, IDC_ATT_DOWNLOAD);
            createControl(L"STATIC", L"Файл копируется из папки uploads в выбранное место.", SS_LEFT, 0,
                          205, 358, 460, 20, hwnd, 0);
            createControl(L"BUTTON", L"Закрыть", WS_TABSTOP | BS_PUSHBUTTON, 0,
                          690, 350, 115, 34, hwnd, IDCANCEL);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_ATT_DOWNLOAD) {
                downloadSelectedAttachment(hwnd);
                return 0;
            }
            if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void openAttachmentsDialog(int ticketId) {
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        MessageBoxW(g_mainHwnd, L"Заявка не найдена.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    if (!canViewTicket(g_currentUser, ticket)) {
        MessageBoxW(g_mainHwnd, L"У вас нет доступа к этой заявке.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    if (loadAttachments(ticketId).empty()) {
        std::wstring message = L"У заявки №" + std::to_wstring(ticketId) + L" нет вложений.";
        MessageBoxW(g_mainHwnd, message.c_str(), L"Скачивание вложения", MB_OK | MB_ICONINFORMATION);
        return;
    }
    g_attTicketId = ticketId;
    std::wstring title = L"Вложения — заявка №" + std::to_wstring(ticketId);
    HWND hwnd = createFixedWindow(L"ServiceDeskAttachments", title.c_str(),
                                  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
                                  WS_EX_DLGMODALFRAME, 820, 400, g_mainHwnd);
    if (hwnd == nullptr) {
        return;
    }
    centerWindow(hwnd);
    runModal(hwnd, g_mainHwnd, 0, 0);
    refreshTickets();
    SetFocus(g_mainList);
}

// ---------- история изменений ----------

LRESULT CALLBACK historyWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            g_histList = createControl(WC_LISTVIEWW, L"",
                                       WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER,
                                       WS_EX_CLIENTEDGE, 15, 15, 1010, 430, hwnd, IDC_HIST_LIST);
            setupListView(g_histList);
            addListColumn(g_histList, 0, L"Дата", 140);
            addListColumn(g_histList, 1, L"Пользователь", 150);
            addListColumn(g_histList, 2, L"Действие", 200);
            addListColumn(g_histList, 3, L"Изменение", 520);

            std::vector<HistoryItem> items = loadHistory(g_historyTicketId);
            for (int i = 0; i < static_cast<int>(items.size()); ++i) {
                const HistoryItem& item = items[i];
                std::vector<std::wstring> values = {item.changed_at, item.user_name, item.action, item.details};
                addListRow(g_histList, i, values, item.id);
            }
            createControl(L"BUTTON", L"Закрыть", WS_TABSTOP | BS_PUSHBUTTON, 0,
                          910, 456, 115, 32, hwnd, IDC_HIST_CLOSE);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_HIST_CLOSE || LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void openHistoryDialog(int ticketId) {
    Ticket ticket;
    if (!getTicket(ticketId, ticket)) {
        MessageBoxW(g_mainHwnd, L"Заявка не найдена.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    if (!canViewTicket(g_currentUser, ticket)) {
        MessageBoxW(g_mainHwnd, L"У вас нет доступа к этой заявке.", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    g_historyTicketId = ticketId;
    std::wstring title = L"История изменений — заявка №" + std::to_wstring(ticketId);
    HWND hwnd = createFixedWindow(L"ServiceDeskHistory", title.c_str(),
                                  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
                                  WS_EX_DLGMODALFRAME, 1040, 500, g_mainHwnd);
    if (hwnd == nullptr) {
        return;
    }
    centerWindow(hwnd);
    runModal(hwnd, g_mainHwnd, 0, 0);
    SetFocus(g_mainList);
}

// ---------- админ-панель ----------

HWND addPageControl(std::vector<HWND>& page, const wchar_t* className, const wchar_t* text, DWORD style,
                    DWORD exStyle, int x, int y, int width, int height, HWND parent, int id = 0) {
    HWND control = createControl(className, text, style, exStyle, x, y, width, height, parent, id);
    page.push_back(control);
    return control;
}

void refreshAdminUsers() {
    if (g_admUsersList == nullptr) {
        return;
    }
    int previousId = getSelectedData(g_admUsersList);
    ListView_DeleteAllItems(g_admUsersList);
    std::vector<User> users = loadUsers();
    for (int i = 0; i < static_cast<int>(users.size()); ++i) {
        const User& user = users[i];
        std::vector<std::wstring> values = {
            std::to_wstring(user.id), user.login, user.full_name, user.email, roleName(user.role)
        };
        addListRow(g_admUsersList, i, values, user.id);
    }
    if (previousId != 0) {
        selectListData(g_admUsersList, previousId);
    }
}

void refreshAdminCategories() {
    if (g_admCatsList == nullptr) {
        return;
    }
    int previousId = getSelectedData(g_admCatsList);
    ListView_DeleteAllItems(g_admCatsList);
    std::vector<Category> categories = loadCategories();
    for (int i = 0; i < static_cast<int>(categories.size()); ++i) {
        const Category& category = categories[i];
        int count = countTicketsInCategory(category.id);
        std::vector<std::wstring> values = {
            std::to_wstring(category.id), category.name, std::to_wstring(count < 0 ? 0 : count)
        };
        addListRow(g_admCatsList, i, values, category.id);
    }
    if (previousId != 0) {
        selectListData(g_admCatsList, previousId);
    }
}

void refreshAdminLogs() {
    if (g_admLogsList == nullptr) {
        return;
    }
    ListView_DeleteAllItems(g_admLogsList);
    std::vector<LogItem> logs = loadLogs(200);
    for (int i = 0; i < static_cast<int>(logs.size()); ++i) {
        const LogItem& item = logs[i];
        std::vector<std::wstring> values = {item.created_at, item.user_name, item.action, item.details};
        addListRow(g_admLogsList, i, values, item.id);
    }
}

void showAdminTab(int tab) {
    for (HWND control : g_admPageUsers) {
        ShowWindow(control, tab == 0 ? SW_SHOW : SW_HIDE);
    }
    for (HWND control : g_admPageCats) {
        ShowWindow(control, tab == 1 ? SW_SHOW : SW_HIDE);
    }
    for (HWND control : g_admPageLogs) {
        ShowWindow(control, tab == 2 ? SW_SHOW : SW_HIDE);
    }
    for (HWND control : g_admPageSmtp) {
        ShowWindow(control, tab == 3 ? SW_SHOW : SW_HIDE);
    }
    if (tab == 0) {
        refreshAdminUsers();
    } else if (tab == 1) {
        refreshAdminCategories();
    } else if (tab == 2) {
        refreshAdminLogs();
    }
}

void adminAddUser(HWND hwnd) {
    int role = comboSelectedData(g_admRole);
    Result result = addUser(g_currentUser, getControlText(g_admLogin), getControlText(g_admPassword),
                            getControlText(g_admFullName), getControlText(g_admEmail), role);
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Добавление пользователя", MB_OK | MB_ICONERROR);
        return;
    }
    setControlText(g_admLogin, L"");
    setControlText(g_admPassword, L"");
    setControlText(g_admFullName, L"");
    setControlText(g_admEmail, L"");
    refreshAdminUsers();
    refreshAdminLogs();
    MessageBoxW(hwnd, result.message.c_str(), L"Пользователь добавлен", MB_OK | MB_ICONINFORMATION);
}

void adminChangeRole(HWND hwnd) {
    int userId = getSelectedData(g_admUsersList);
    if (userId == 0) {
        MessageBoxW(hwnd, L"Выберите пользователя в таблице.", L"Смена роли", MB_OK | MB_ICONINFORMATION);
        return;
    }
    int role = comboSelectedData(g_admRole);
    Result result = changeUserRole(g_currentUser, userId, role);
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Смена роли", MB_OK | MB_ICONERROR);
        return;
    }
    refreshAdminUsers();
    refreshAdminLogs();
    MessageBoxW(hwnd, result.message.c_str(), L"Роль изменена", MB_OK | MB_ICONINFORMATION);
}

void adminChangeEmail(HWND hwnd) {
    int userId = getSelectedData(g_admUsersList);
    if (userId == 0) {
        MessageBoxW(hwnd, L"Выберите пользователя в таблице.", L"Смена Email", MB_OK | MB_ICONINFORMATION);
        return;
    }
    Result result = changeUserEmail(g_currentUser, userId, getControlText(g_admEmail));
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Смена Email", MB_OK | MB_ICONERROR);
        return;
    }
    refreshAdminUsers();
    refreshAdminLogs();
    MessageBoxW(hwnd, result.message.c_str(), L"Email изменён", MB_OK | MB_ICONINFORMATION);
}

void adminSaveSmtp(HWND hwnd) {
    std::wstring server = trimW(getControlText(g_admSmtpServer));
    std::wstring portText = trimW(getControlText(g_admSmtpPort));
    std::wstring user = trimW(getControlText(g_admSmtpUser));
    std::wstring password = getControlText(g_admSmtpPassword);
    std::wstring fromEmail = trimW(getControlText(g_admSmtpFromEmail));
    std::wstring fromName = trimW(getControlText(g_admSmtpFromName));

    int port = 0;
    std::wistringstream inPort(portText);
    if (!(inPort >> port) || port < 1 || port > 65535) {
        MessageBoxW(hwnd, L"Порт должен быть числом от 1 до 65535.", L"Настройки SMTP", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!fromEmail.empty() && !isValidEmail(fromEmail)) {
        MessageBoxW(hwnd, L"Введите корректный Email отправителя, например servicedesk@example.com.",
                    L"Настройки SMTP", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!server.empty() && fromEmail.empty()) {
        MessageBoxW(hwnd, L"Для отправки писем укажите Email отправителя.", L"Настройки SMTP", MB_OK | MB_ICONWARNING);
        return;
    }

    g_smtp.server = server;
    g_smtp.port = port;
    g_smtp.user = user;
    g_smtp.password = password;
    g_smtp.from_email = fromEmail;
    g_smtp.from_name = fromName.empty() ? L"Service Desk" : fromName;
    g_smtp.use_ssl = SendMessageW(g_admSmtpSsl, BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (!saveSmtpSettings()) {
        MessageBoxW(hwnd, L"Не удалось сохранить настройки в data\\smtp.ini.", L"Настройки SMTP", MB_OK | MB_ICONERROR);
        return;
    }

    writeLog(g_currentUser.id, L"Изменение настроек SMTP",
             L"Сервер: " + (server.empty() ? std::wstring(L"не настроен") : server) +
             L", порт: " + std::to_wstring(port) + L", SSL: " + (g_smtp.use_ssl ? L"да" : L"нет") +
             L", отправитель: " + (fromEmail.empty() ? std::wstring(L"не указан") : fromEmail));
    refreshAdminLogs();
    MessageBoxW(hwnd,
                server.empty()
                    ? L"Настройки сохранены. SMTP-сервер не заполнен: письма будут только сохраняться в папку emails."
                    : L"Настройки SMTP сохранены.",
                L"Настройки SMTP", MB_OK | MB_ICONINFORMATION);
}

void adminAddCategory(HWND hwnd) {
    Result result = addCategory(g_currentUser, getControlText(g_admCatName));
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Добавление категории", MB_OK | MB_ICONERROR);
        return;
    }
    setControlText(g_admCatName, L"");
    refreshAdminCategories();
    refreshAdminLogs();
    MessageBoxW(hwnd, result.message.c_str(), L"Категория добавлена", MB_OK | MB_ICONINFORMATION);
}

void adminDeleteCategory(HWND hwnd) {
    int categoryId = getSelectedData(g_admCatsList);
    if (categoryId == 0) {
        MessageBoxW(hwnd, L"Выберите категорию в таблице.", L"Удаление категории", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (MessageBoxW(hwnd, L"Удалить выбранную категорию?", L"Подтверждение",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    Result result = deleteCategory(g_currentUser, categoryId);
    if (!result.ok) {
        MessageBoxW(hwnd, result.message.c_str(), L"Удаление категории", MB_OK | MB_ICONERROR);
        return;
    }
    refreshAdminCategories();
    refreshAdminLogs();
    MessageBoxW(hwnd, result.message.c_str(), L"Категория удалена", MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK adminWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE: {
            g_admTab = createControl(WC_TABCONTROLW, L"", WS_TABSTOP | TCS_FIXEDWIDTH | WS_CLIPSIBLINGS, 0,
                                     10, 10, 800, 520, hwnd, IDC_ADM_TAB);
            TabCtrl_SetItemSize(g_admTab, 160, 26);
            const wchar_t* tabTitles[] = {L"Пользователи", L"Категории", L"Журнал действий", L"SMTP и Email"};
            for (int i = 0; i < 4; ++i) {
                TCITEMW item{};
                item.mask = TCIF_TEXT;
                item.pszText = const_cast<LPWSTR>(tabTitles[i]);
                TabCtrl_InsertItem(g_admTab, i, &item);
            }

            g_admPageUsers.clear();
            g_admPageCats.clear();
            g_admPageLogs.clear();
            g_admPageSmtp.clear();

            // вкладка "Пользователи"
            g_admUsersList = addPageControl(g_admPageUsers, WC_LISTVIEWW, L"",
                                            WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER,
                                            WS_EX_CLIENTEDGE, 24, 48, 772, 240, hwnd, IDC_ADM_USERS_LIST);
            setupListView(g_admUsersList);
            addListColumn(g_admUsersList, 0, L"ID", 40);
            addListColumn(g_admUsersList, 1, L"Логин", 100);
            addListColumn(g_admUsersList, 2, L"ФИО", 200);
            addListColumn(g_admUsersList, 3, L"Email", 220);
            addListColumn(g_admUsersList, 4, L"Роль", 140);

            addPageControl(g_admPageUsers, L"STATIC", L"Логин:", SS_LEFT, 0, 24, 306, 65, 20, hwnd);
            g_admLogin = addPageControl(g_admPageUsers, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                        95, 302, 140, 24, hwnd, IDC_ADM_LOGIN);
            addPageControl(g_admPageUsers, L"STATIC", L"ФИО:", SS_LEFT, 0, 250, 306, 45, 20, hwnd);
            g_admFullName = addPageControl(g_admPageUsers, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                                           WS_EX_CLIENTEDGE, 300, 302, 185, 24, hwnd, IDC_ADM_FULLNAME);
            addPageControl(g_admPageUsers, L"STATIC", L"Email:", SS_LEFT, 0, 500, 306, 50, 20, hwnd);
            g_admEmail = addPageControl(g_admPageUsers, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                                        WS_EX_CLIENTEDGE, 555, 302, 225, 24, hwnd, IDC_ADM_EMAIL);

            addPageControl(g_admPageUsers, L"STATIC", L"Пароль:", SS_LEFT, 0, 24, 338, 70, 20, hwnd);
            g_admPassword = addPageControl(g_admPageUsers, L"EDIT", L"", WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
                                           WS_EX_CLIENTEDGE, 95, 334, 140, 24, hwnd, IDC_ADM_PASSWORD);
            addPageControl(g_admPageUsers, L"STATIC", L"Роль:", SS_LEFT, 0, 250, 338, 45, 20, hwnd);
            g_admRole = addPageControl(g_admPageUsers, L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
                                       300, 334, 185, 200, hwnd, IDC_ADM_ROLE);
            comboAdd(g_admRole, roleName(ROLE_REQUESTER), ROLE_REQUESTER);
            comboAdd(g_admRole, roleName(ROLE_EXECUTOR), ROLE_EXECUTOR);
            comboAdd(g_admRole, roleName(ROLE_ADMIN), ROLE_ADMIN);
            SendMessageW(g_admRole, CB_SETCURSEL, 0, 0);

            addPageControl(g_admPageUsers, L"BUTTON", L"Добавить пользователя", WS_TABSTOP | BS_PUSHBUTTON, 0,
                           95, 376, 175, 32, hwnd, IDC_ADM_ADD_USER);
            addPageControl(g_admPageUsers, L"BUTTON", L"Изменить роль выбранного", WS_TABSTOP | BS_PUSHBUTTON, 0,
                           280, 376, 215, 32, hwnd, IDC_ADM_CHANGE_ROLE);
            addPageControl(g_admPageUsers, L"BUTTON", L"Изменить Email выбранного", WS_TABSTOP | BS_PUSHBUTTON, 0,
                           505, 376, 215, 32, hwnd, IDC_ADM_CHANGE_EMAIL);
            addPageControl(g_admPageUsers, L"STATIC",
                           L"Для смены роли или Email выберите пользователя в таблице, укажите новые значения и нажмите нужную кнопку.",
                           SS_LEFT, 0, 95, 420, 690, 36, hwnd);

            // вкладка "Категории"
            g_admCatsList = addPageControl(g_admPageCats, WC_LISTVIEWW, L"",
                                           WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER,
                                           WS_EX_CLIENTEDGE, 24, 48, 772, 300, hwnd, IDC_ADM_CATS_LIST);
            setupListView(g_admCatsList);
            addListColumn(g_admCatsList, 0, L"ID", 50);
            addListColumn(g_admCatsList, 1, L"Название", 560);
            addListColumn(g_admCatsList, 2, L"Заявок", 100);

            addPageControl(g_admPageCats, L"STATIC", L"Название:", SS_LEFT, 0, 24, 366, 75, 20, hwnd);
            g_admCatName = addPageControl(g_admPageCats, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                                          WS_EX_CLIENTEDGE, 105, 362, 320, 24, hwnd, IDC_ADM_CAT_NAME);
            addPageControl(g_admPageCats, L"BUTTON", L"Добавить категорию", WS_TABSTOP | BS_PUSHBUTTON, 0,
                           445, 358, 160, 32, hwnd, IDC_ADM_ADD_CAT);
            addPageControl(g_admPageCats, L"BUTTON", L"Удалить выбранную", WS_TABSTOP | BS_PUSHBUTTON, 0,
                           615, 358, 160, 32, hwnd, IDC_ADM_DELETE_CAT);
            addPageControl(g_admPageCats, L"STATIC", L"Категорию, к которой уже привязаны заявки, удалить нельзя.",
                           SS_LEFT, 0, 105, 412, 600, 20, hwnd);

            // вкладка "Журнал действий"
            g_admLogsList = addPageControl(g_admPageLogs, WC_LISTVIEWW, L"",
                                           WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER,
                                           WS_EX_CLIENTEDGE, 24, 48, 772, 420, hwnd, IDC_ADM_LOGS_LIST);
            setupListView(g_admLogsList);
            addListColumn(g_admLogsList, 0, L"Дата", 145);
            addListColumn(g_admLogsList, 1, L"Пользователь", 140);
            addListColumn(g_admLogsList, 2, L"Действие", 180);
            addListColumn(g_admLogsList, 3, L"Детали", 500);
            addPageControl(g_admPageLogs, L"BUTTON", L"Обновить журнал", WS_TABSTOP | BS_PUSHBUTTON, 0,
                           24, 476, 150, 30, hwnd, IDC_ADM_REFRESH_LOGS);

            // вкладка "SMTP и Email"
            addPageControl(g_admPageSmtp, L"STATIC", L"SMTP-сервер:", SS_LEFT, 0, 24, 52, 120, 20, hwnd);
            g_admSmtpServer = addPageControl(g_admPageSmtp, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                             160, 48, 280, 24, hwnd, IDC_ADM_SMTP_SERVER);
            addPageControl(g_admPageSmtp, L"STATIC", L"Порт:", SS_LEFT, 0, 460, 52, 50, 20, hwnd);
            g_admSmtpPort = addPageControl(g_admPageSmtp, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                           520, 48, 80, 24, hwnd, IDC_ADM_SMTP_PORT);
            addPageControl(g_admPageSmtp, L"STATIC", L"Логин:", SS_LEFT, 0, 24, 88, 120, 20, hwnd);
            g_admSmtpUser = addPageControl(g_admPageSmtp, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
                                           160, 84, 280, 24, hwnd, IDC_ADM_SMTP_USER);
            addPageControl(g_admPageSmtp, L"STATIC", L"Пароль:", SS_LEFT, 0, 460, 88, 60, 20, hwnd);
            g_admSmtpPassword = addPageControl(g_admPageSmtp, L"EDIT", L"", WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
                                               WS_EX_CLIENTEDGE, 520, 84, 250, 24, hwnd, IDC_ADM_SMTP_PASSWORD);
            addPageControl(g_admPageSmtp, L"STATIC", L"Email отправителя:", SS_LEFT, 0, 24, 124, 135, 20, hwnd);
            g_admSmtpFromEmail = addPageControl(g_admPageSmtp, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                                                WS_EX_CLIENTEDGE, 165, 120, 270, 24, hwnd, IDC_ADM_SMTP_FROM_EMAIL);
            addPageControl(g_admPageSmtp, L"STATIC", L"Имя отправителя:", SS_LEFT, 0, 460, 124, 125, 20, hwnd);
            g_admSmtpFromName = addPageControl(g_admPageSmtp, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
                                               WS_EX_CLIENTEDGE, 590, 120, 180, 24, hwnd, IDC_ADM_SMTP_FROM_NAME);
            g_admSmtpSsl = addPageControl(g_admPageSmtp, L"BUTTON", L"Использовать SSL/TLS (UseSsl)",
                                          WS_TABSTOP | BS_AUTOCHECKBOX, 0, 165, 156, 280, 24, hwnd, IDC_ADM_SMTP_SSL);
            addPageControl(g_admPageSmtp, L"BUTTON", L"Сохранить настройки SMTP", WS_TABSTOP | BS_PUSHBUTTON, 0,
                           165, 194, 210, 32, hwnd, IDC_ADM_SAVE_SMTP);
            addPageControl(g_admPageSmtp, L"STATIC",
                           L"Без SMTP-сервера письма не отправляются, но каждое уведомление сохраняется в папку emails.\r\n"
                           L"Обычно нужен SSL и порт 465; без шифрования — порт 25.\r\n"
                           L"Пароль хранится в data\\smtp.ini в открытом виде (учебный проект).",
                           SS_LEFT, 0, 24, 240, 760, 84, hwnd);

            setControlText(g_admSmtpServer, g_smtp.server);
            setControlText(g_admSmtpPort, std::to_wstring(g_smtp.port));
            setControlText(g_admSmtpUser, g_smtp.user);
            setControlText(g_admSmtpPassword, g_smtp.password);
            setControlText(g_admSmtpFromEmail, g_smtp.from_email);
            setControlText(g_admSmtpFromName, g_smtp.from_name);
            SendMessageW(g_admSmtpSsl, BM_SETCHECK, g_smtp.use_ssl ? BST_CHECKED : BST_UNCHECKED, 0);

            TabCtrl_SetCurSel(g_admTab, 0);
            showAdminTab(0);
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_ADM_ADD_USER) {
                adminAddUser(hwnd);
                return 0;
            }
            if (id == IDC_ADM_CHANGE_ROLE) {
                adminChangeRole(hwnd);
                return 0;
            }
            if (id == IDC_ADM_CHANGE_EMAIL) {
                adminChangeEmail(hwnd);
                return 0;
            }
            if (id == IDC_ADM_ADD_CAT) {
                adminAddCategory(hwnd);
                return 0;
            }
            if (id == IDC_ADM_DELETE_CAT) {
                adminDeleteCategory(hwnd);
                return 0;
            }
            if (id == IDC_ADM_REFRESH_LOGS) {
                refreshAdminLogs();
                return 0;
            }
            if (id == IDC_ADM_SAVE_SMTP) {
                adminSaveSmtp(hwnd);
                return 0;
            }
            if (id == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }
        case WM_NOTIFY: {
            NMHDR* header = reinterpret_cast<NMHDR*>(lParam);
            if (header->idFrom == IDC_ADM_TAB && header->code == TCN_SELCHANGE) {
                showAdminTab(TabCtrl_GetCurSel(g_admTab));
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_CTLCOLORSTATIC:
            SetBkColor(reinterpret_cast<HDC>(wParam), GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void openAdminPanel() {
    if (g_currentUser.role != ROLE_ADMIN) {
        return;
    }
    HWND hwnd = createFixedWindow(L"ServiceDeskAdmin", L"Админ-панель",
                                  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN,
                                  WS_EX_DLGMODALFRAME, 820, 540, g_mainHwnd);
    if (hwnd == nullptr) {
        return;
    }
    centerWindow(hwnd);
    runModal(hwnd, g_mainHwnd, 0, 0);
    refreshTickets();
    SetFocus(g_mainList);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    g_hInst = hInstance;

    INITCOMMONCONTROLSEX commonControls{};
    commonControls.dwSize = sizeof(commonControls);
    commonControls.dwICC = ICC_LISTVIEW_CLASSES | ICC_TAB_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&commonControls);

    g_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                         DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    g_boldFont = CreateFontW(-17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    g_titleFont = CreateFontW(-28, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                              DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    bool classesOk = registerWindowClass(L"ServiceDeskLogin", loginWndProc) &&
                     registerWindowClass(L"ServiceDeskRegister", registerWndProc) &&
                     registerWindowClass(L"ServiceDeskMain", mainWndProc, CS_HREDRAW | CS_VREDRAW) &&
                     registerWindowClass(L"ServiceDeskCreate", createDialogWndProc) &&
                     registerWindowClass(L"ServiceDeskTicket", ticketDialogWndProc) &&
                     registerWindowClass(L"ServiceDeskAttachments", attachmentsWndProc) &&
                     registerWindowClass(L"ServiceDeskHistory", historyWndProc) &&
                     registerWindowClass(L"ServiceDeskAdmin", adminWndProc);
    if (!classesOk) {
        MessageBoxW(nullptr, L"Не удалось зарегистрировать окна приложения.", L"Ошибка запуска", MB_OK | MB_ICONERROR);
        return 1;
    }

    std::wstring error;
    if (!initDatabase(error)) {
        MessageBoxW(nullptr, error.c_str(), L"Ошибка запуска Service Desk", MB_OK | MB_ICONERROR);
        return 1;
    }

    g_mainHwnd = createMainWindow();
    if (g_mainHwnd == nullptr) {
        MessageBoxW(nullptr, L"Не удалось создать главное окно.", L"Ошибка запуска", MB_OK | MB_ICONERROR);
        return 1;
    }
    g_loginHwnd = createLoginWindow();
    if (g_loginHwnd == nullptr) {
        MessageBoxW(nullptr, L"Не удалось создать окно входа.", L"Ошибка запуска", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(g_loginHwnd, SW_SHOWNORMAL);
    UpdateWindow(g_loginHwnd);
    SetForegroundWindow(g_loginHwnd);
    SetFocus(g_loginUser);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (g_loginHwnd != nullptr && IsWindowVisible(g_loginHwnd)) {
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN) {
                HWND focus = GetFocus();
                if (focus == g_loginUser || focus == g_loginPass) {
                    SendMessageW(g_loginBtn, BM_CLICK, 0, 0);
                    continue;
                }
            }
            if (IsDialogMessageW(g_loginHwnd, &msg)) {
                continue;
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_mainHwnd != nullptr) {
        DestroyWindow(g_mainHwnd);
        g_mainHwnd = nullptr;
    }
    if (g_loginHwnd != nullptr) {
        DestroyWindow(g_loginHwnd);
        g_loginHwnd = nullptr;
    }
    if (g_db != nullptr) {
        sqlite3_close(g_db);
        g_db = nullptr;
    }
    if (g_font != nullptr) {
        DeleteObject(g_font);
    }
    if (g_boldFont != nullptr) {
        DeleteObject(g_boldFont);
    }
    if (g_titleFont != nullptr) {
        DeleteObject(g_titleFont);
    }
    return 0;
}
