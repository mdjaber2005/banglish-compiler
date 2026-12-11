#include "compiler.h"
#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  using sock_t = SOCKET;
  #define CLOSE_SOCK closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <unistd.h>
  #include <arpa/inet.h>
  using sock_t = int;
  #define INVALID_SOCKET -1
  #define CLOSE_SOCK close
#endif

#ifdef USE_LIBPQ
  #include <libpq-fe.h>
#endif

std::string readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return "";
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void logToDatabase(bool success, const std::string& errorType, int codeLength) {
#ifdef USE_LIBPQ
    const char* connStr = std::getenv("DATABASE_URL");
    if (!connStr) return;

    PGconn* conn = PQconnectdb(connStr);
    if (PQstatus(conn) != CONNECTION_OK) {
        std::cerr << "DB error: " << PQerrorMessage(conn) << "\n";
        PQfinish(conn);
        return;
    }

    std::string sl = success ? "true" : "false";
    std::string cl = std::to_string(codeLength);
    const char* params[3] = { sl.c_str(), errorType.c_str(), cl.c_str() };
    PGresult* res = PQexecParams(conn,
        "INSERT INTO compile_logs (success, error_type, code_length) VALUES ($1, $2, $3)",
        3, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
        std::cerr << "DB insert failed: " << PQerrorMessage(conn) << "\n";
    PQclear(res);
    PQfinish(conn);
#else
    (void)success; (void)errorType; (void)codeLength;
#endif
}

std::string extractJsonField(const std::string& body, const std::string& key) {
    auto k = "\"" + key + "\":\"";
    auto p = body.find(k);
    if (p == std::string::npos) return "";
    p += k.size();
    std::string out;
    bool esc = false;
    for (size_t i = p; i < body.size(); ++i) {
        char c = body[i];
        if (esc) {
            if (c == 'n') out += '\n';
            else if (c == 't') out += '\t';
            else if (c == 'r') out += '\r';
            else out += c;
            esc = false;
        } else if (c == '\\') {
            esc = true;
        } else if (c == '"') {
            break;
        } else {
            out += c;
        }
    }
    return out;
}

std::string handleCompile(const std::string& body) {
    std::string code  = extractJsonField(body, "code");
    std::string input = extractJsonField(body, "input");
    std::string result = compileBanglish(code, input);

    bool success = result.find("\"success\":true") != std::string::npos;
    std::string errType = success ? "none" : "compile_error";
    logToDatabase(success, errType, (int)code.size());

    return result;
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    const char* portStr = std::getenv("PORT");
    int port = portStr ? std::atoi(portStr) : 8080;

    sock_t srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) {
        std::cerr << "socket failed\n";
        return 1;
    }

    int opt = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR,
               (const char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) {
        std::cerr << "bind failed on port " << port << "\n";
        return 1;
    }
    listen(srv, 16);

    std::cout << "Banglish Compiler server on http://localhost:" << port << "\n";

    while (true) {
        sock_t cli = accept(srv, nullptr, nullptr);
        if (cli == INVALID_SOCKET) continue;

        std::string req;
        char buf[4096];
        int n;
        while ((n = recv(cli, buf, sizeof(buf), 0)) > 0) {
            req.append(buf, n);
            auto hdrEnd = req.find("\r\n\r\n");
            if (hdrEnd != std::string::npos) {
                auto cl = req.find("Content-Length:");
                if (cl != std::string::npos) {
                    int len = std::stoi(req.substr(cl + 15));
                    size_t bodyStart = hdrEnd + 4;
                    if (req.size() - bodyStart >= (size_t)len) break;
                } else break;
            }
        }

        std::string method, path;
        std::stringstream ss(req);
        ss >> method >> path;

        std::string respBody, ctype = "text/plain", status = "200 OK";

        // HANDLE CORS PREFLIGHT (OPTIONS request)
        if (method == "OPTIONS") {
            status = "204 No Content";
            respBody = "";
        } 
        else if (method == "GET" && (path == "/" || path == "/index.html")) {
            respBody = readFile("frontend/index.html");
            ctype = "text/html";
        } else if (method == "GET" && path == "/style.css") {
            respBody = readFile("frontend/style.css");
            ctype = "text/css";
        } else if (method == "GET" && path == "/app.js") {
            respBody = readFile("frontend/app.js");
            ctype = "application/javascript";
        } else if (method == "GET" && path == "/bg.js") {
            respBody = readFile("frontend/bg.js");
            ctype = "application/javascript";
        } else if (method == "POST" && path == "/compile") {
            auto hdrEnd = req.find("\r\n\r\n");
            respBody = handleCompile(req.substr(hdrEnd + 4));
            ctype = "application/json";
        } else {
            status = "404 Not Found";
            respBody = "Not found";
        }

        // --- ADDED FULL CORS HEADERS HERE ---
        std::string out = "HTTP/1.1 " + status + "\r\n"
                          "Content-Type: " + ctype + "\r\n"
                          "Access-Control-Allow-Origin: *\r\n"
                          "Access-Control-Allow-Methods: POST, GET, OPTIONS\r\n"
                          "Access-Control-Allow-Headers: Content-Type, Authorization\r\n"
                          "Content-Length: " + std::to_string(respBody.size()) + "\r\n\r\n" + respBody;
        
        send(cli, out.c_str(), (int)out.size(), 0);
        CLOSE_SOCK(cli);
    }
    return 0;
}