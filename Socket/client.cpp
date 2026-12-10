#define _WIN32_WINNT 0x0600
#define _USE_MATH_DEFINES
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET serverFd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverFd == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9012);

    if (bind(serverFd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == SOCKET_ERROR)
    {
        cerr << "bind() failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    if (listen(serverFd, 1) == SOCKET_ERROR)
    {
        cerr << "listen() failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    cout << "TCP Calculator Server listening on port 9012...\n";

    SOCKET clientFd = accept(serverFd, nullptr, nullptr);
    if (clientFd == INVALID_SOCKET)
    {
        cerr << "accept() failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    char buf[512] = {0};
    int n = recv(clientFd, buf, sizeof(buf) - 1, 0);
    string expr(buf, max(0, n));

    istringstream iss(expr);
    string op;
    double a = 0.0, b = 0.0;
    iss >> op >> a;

    ostringstream oss;
    if (op == "+")
    {
        iss >> b;
        oss << (a + b);
    }
    else if (op == "-")
    {
        iss >> b;
        oss << (a - b);
    }
    else if (op == "*")
    {
        iss >> b;
        oss << (a * b);
    }
    else if (op == "/")
    {
        iss >> b;
        if (b == 0.0)
            oss << "Error: Division by zero";
        else
            oss << (a / b);
    }
    else if (op == "sin")
    {
        oss << sin(a * M_PI / 180.0); // input angle in degrees
    }
    else if (op == "cos")
    {
        oss << cos(a * M_PI / 180.0);
    }
    else if (op == "tan")
    {
        oss << tan(a * M_PI / 180.0);
    }
    else
    {
        oss << "Unsupported operation";
    }

    string res = oss.str();
    send(clientFd, res.c_str(), static_cast<int>(res.size()), 0);

    closesocket(clientFd);
    closesocket(serverFd);
    WSACleanup();
    return 0;
}