// 展示页「一键同步到 bat」本地服务（C++ / WinSock2，替代原 bat_sync_server.py）。
// 仅监听 127.0.0.1:8765，允许 file:// 页面跨域调用，不产生额外源文件。
// 用法：BatSyncServer.exe [port] [--root 项目根目录]
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "json_parser.h"

#pragma comment(lib, "Ws2_32.lib")

using namespace coffee;

namespace {

constexpr int DEFAULT_PORT = 8765;
constexpr size_t MAX_BODY = 256 * 1024;
std::atomic<bool> running{true};

QString resolveRoot() {
    for (const QString& arg : QCoreApplication::arguments()) {
        if (arg == QStringLiteral("--root")) continue;
    }
    const QStringList args = QCoreApplication::arguments();
    for (int i = 0; i < args.size() - 1; ++i) {
        if (args[i] == QStringLiteral("--root")) return QDir::cleanPath(args[i + 1]);
    }
    const QString cwd = QDir::currentPath();
    if (QFileInfo::exists(QDir(cwd).filePath(QStringLiteral("启动咖啡店系统.bat")))) return cwd;
    const QString exe = QCoreApplication::applicationDirPath();
    return QDir::cleanPath(QDir(exe).filePath(QStringLiteral("../../")));
}

std::string toUtf8(const QString& s) {
    const QByteArray b = s.toUtf8();
    return std::string(b.constData(), static_cast<size_t>(b.size()));
}

QString fromUtf8(const char* data, size_t len) {
    return QString::fromUtf8(data, static_cast<int>(len));
}

int hexVal(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

bool base64Decode(const std::string& input, std::string& output) {
    output.clear();
    if (input.size() % 4 != 0) return false;
    int val = 0;
    int bits = -8;
    for (unsigned char c : input) {
        if (c == '=') break;
        const int d = hexVal(c);
        if (d < 0) return false;
        val = (val << 6) | d;
        bits += 6;
        if (bits >= 0) {
            output.push_back(static_cast<char>((val >> bits) & 0xFF));
            bits -= 8;
        }
    }
    return !output.empty();
}

void sendResponse(SOCKET sock, int code, const QString& body) {
    const std::string content = toUtf8(body);
    const char* reason = code == 200 ? "OK" :
                         code == 204 ? "No Content" :
                         code == 404 ? "Not Found" :
                         code == 413 ? "Payload Too Large" : "Internal Server Error";
    std::string response = "HTTP/1.1 " + std::to_string(code) + " " + reason + "\r\n";
    response += "Content-Type: application/json; charset=utf-8\r\n";
    response += "Content-Length: " + std::to_string(content.size()) + "\r\n";
    response += "Access-Control-Allow-Origin: *\r\n";
    response += "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    response += "Access-Control-Allow-Headers: Content-Type\r\n";
    response += "Cache-Control: no-store\r\n";
    response += "Connection: close\r\n\r\n";
    if (code != 204) response += content;
    send(sock, response.data(), static_cast<int>(response.size()), 0);
}

void writeFileAtomic(const QString& path, const std::string& data) {
    const QString tmp = path + QStringLiteral(".tmp");
    {
        std::ofstream out(tmp.toStdWString(), std::ios::binary | std::ios::trunc);
        if (!out.is_open()) throw std::runtime_error("无法写入临时文件");
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        out.close();
        if (!out) throw std::runtime_error("临时文件写入失败");
    }
    if (!MoveFileExW(tmp.toStdWString().c_str(), path.toStdWString().c_str(),
                     MOVEFILE_REPLACE_EXISTING)) {
        // 目标 bat 被正在运行的 cmd 窗口占用时，退化为原地覆盖写入
        HANDLE h = CreateFileW(path.toStdWString().c_str(), GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            DeleteFileW(tmp.toStdWString().c_str());
            throw std::runtime_error("无法替换或覆盖目标文件（请关闭正在运行的 bat 窗口）");
        }
        BOOL ok = SetEndOfFile(h);
        DWORD written = 0;
        if (ok && !data.empty()) {
            ok = WriteFile(h, data.data(), static_cast<DWORD>(data.size()), &written, nullptr);
        }
        CloseHandle(h);
        DeleteFileW(tmp.toStdWString().c_str());
        if (!ok || written != data.size()) {
            throw std::runtime_error("覆盖目标文件失败");
        }
    }
}

void handleClient(SOCKET sock, const QString& root) {
    std::string raw;
    char buf[8192];
    size_t headerEnd = std::string::npos;
    while (headerEnd == std::string::npos) {
        const int n = recv(sock, buf, sizeof(buf), 0);
        if (n <= 0) { closesocket(sock); return; }
        raw.append(buf, static_cast<size_t>(n));
        headerEnd = raw.find("\r\n\r\n");
        if (raw.size() > MAX_BODY + 65536) {
            sendResponse(sock, 413, R"({"ok":false,"error":"Headers too large"})");
            closesocket(sock);
            return;
        }
    }
    const std::string headers = raw.substr(0, headerEnd);
    std::string body = raw.substr(headerEnd + 4);

    std::string method, path;
    {
        const auto firstLineEnd = headers.find("\r\n");
        std::istringstream iss(headers.substr(0, firstLineEnd));
        iss >> method >> path;
    }
    const auto q = path.find('?');
    if (q != std::string::npos) path = path.substr(0, q);

    size_t contentLength = 0;
    {
        const std::string lower = headers;
        const auto pos = lower.find("Content-Length:");
        if (pos != std::string::npos) {
            contentLength = std::stoull(headers.substr(pos + 15));
        }
    }
    while (body.size() < contentLength) {
        const int n = recv(sock, buf, sizeof(buf), 0);
        if (n <= 0) break;
        body.append(buf, static_cast<size_t>(n));
    }

    const QString batPath = QDir(root).filePath(QStringLiteral("启动咖啡店系统.bat"));
    try {
        if (method == "OPTIONS") {
            sendResponse(sock, 204, QString());
        } else if (method == "GET" && path == "/api/ping") {
            sendResponse(sock, 200, QStringLiteral(R"({"ok":true,"bat":"启动咖啡店系统.bat","exists":%1})")
                                       .arg(QFileInfo::exists(batPath) ? QStringLiteral("true") : QStringLiteral("false")));
        } else if (method == "GET" && path == "/api/orders") {
            // 读取桌面程序落盘的 orders.txt，供展示页统计报表同步系统订单
            const QString ordersPath = QDir(root).filePath(QStringLiteral("data/orders.txt"));
            std::ifstream in(ordersPath.toStdWString(), std::ios::binary);
            struct Row { QStringList cols; };
            std::vector<Row> rows;
            if (in.is_open()) {
                std::string line;
                std::getline(in, line); // 跳过首行版本头
                while (std::getline(in, line)) {
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    if (line.empty()) continue;
                    const QString q = fromUtf8(line.data(), line.size());
                    const QStringList cols = q.split('|');
                    if (cols.size() >= 5) rows.push_back(Row{cols});
                }
            }
            // 与桌面程序 OrderManager::all() 一致：按下单时间倒序、同秒按订单号升序
            std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
                if (a.cols[1] != b.cols[1]) return a.cols[1] > b.cols[1];
                return a.cols[0] < b.cols[0];
            });
            QStringList items;
            for (const Row& row : rows) {
                const QString strategy = row.cols.size() > 5 ? row.cols[5] : QStringLiteral("正常价");
                const QString saving = row.cols.size() > 6 ? row.cols[6] : QStringLiteral("0.00");
                const QString mode = row.cols.size() > 7 ? row.cols[7] : QStringLiteral("堂食");
                const QString table = row.cols.size() > 8 ? row.cols[8] : QString();
                const QString note = row.cols.size() > 9 ? row.cols[9] : QString();
                const QString json = QStringLiteral(R"({"id":%1,"time":%2,"status":%3,"total":%4,"summary":%5,"strategy":%6,"saving":%7,"mode":%8,"table":%9,"note":%10})")
                         .arg(JsonValue::quote(row.cols[0]), JsonValue::quote(row.cols[1]),
                              JsonValue::quote(row.cols[2]), JsonValue::quote(row.cols[3]),
                              JsonValue::quote(row.cols[4]), JsonValue::quote(strategy),
                              JsonValue::quote(saving))
                         .arg(JsonValue::quote(mode), JsonValue::quote(table), JsonValue::quote(note));
                items << json;
            }
            sendResponse(sock, 200, QStringLiteral(R"({"ok":true,"orders":[%1]})").arg(items.join(',')));
        } else if (method == "POST" && path == "/api/bat") {
            if (contentLength == 0 || contentLength > MAX_BODY) {
                sendResponse(sock, 413, R"({"ok":false,"error":"Invalid body size"})");
            } else {
                const JsonValue payload = JsonValue::parse(fromUtf8(body.data(), body.size()));
                const JsonValue* b64 = payload.find(QStringLiteral("content_b64"));
                std::string decoded;
                if (!b64 || !base64Decode(b64->toString().toStdString(), decoded) ||
                    decoded.find("@echo off") == std::string::npos) {
                    throw std::runtime_error("Invalid bat content");
                }
                writeFileAtomic(batPath, decoded);
                if (const JsonValue* state = payload.find(QStringLiteral("state"))) {
                    if (state->isObject()) {
                        const QString infoDir = QDir(root).filePath(QStringLiteral("data"));
                        QDir().mkpath(infoDir);
                        writeFileAtomic(QDir(infoDir).filePath(QStringLiteral("bat_sync_info.json")),
                                        toUtf8(state->dump()));
                    }
                }
                sendResponse(sock, 200, QStringLiteral(R"({"ok":true,"path":%1,"bytes":%2})")
                                           .arg(JsonValue::quote(QDir::toNativeSeparators(batPath)),
                                                QString::number(decoded.size())));
            }
        } else {
            sendResponse(sock, 404, R"({"ok":false,"error":"Not found"})");
        }
    } catch (const std::exception& e) {
        sendResponse(sock, 500, QStringLiteral(R"({"ok":false,"error":%1})")
                                   .arg(JsonValue::quote(QString::fromStdString(e.what()))));
    }
    closesocket(sock);
}

} // namespace

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    // 源码以 /utf-8 编译，Windows 控制台默认 GBK(936)，需显式切到 UTF-8 避免中文乱码
    SetConsoleOutputCP(CP_UTF8);
    int port = DEFAULT_PORT;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == QStringLiteral("--root")) { ++i; continue; }
        bool ok = false;
        const int p = args[i].toInt(&ok);
        if (ok && p > 0 && p < 65536) port = p;
    }
    const QString root = resolveRoot();

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup 失败\n";
        return 1;
    }
    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == INVALID_SOCKET) {
        std::cerr << "socket 创建失败\n";
        WSACleanup();
        return 1;
    }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<u_short>(port));
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "绑定 127.0.0.1:" << port << " 失败（端口可能被占用）\n";
        closesocket(server);
        WSACleanup();
        return 1;
    }
    listen(server, SOMAXCONN);
    std::cout << "============================================================\n"
              << "启动脚本原地同步服务已启动 (C++)\n"
              << "  目标文件: " << toUtf8(QDir(root).filePath(QStringLiteral("启动咖啡店系统.bat"))) << "\n"
              << "  监听地址: 127.0.0.1:" << port << "\n"
              << "  保持本窗口运行，回到 本页面.html 点「一键同步到 bat」\n"
              << "  按 Ctrl+C 停止\n"
              << "============================================================" << std::endl;

    while (running) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) break;
        std::thread(handleClient, client, root).detach();
    }
    closesocket(server);
    WSACleanup();
    return 0;
}
