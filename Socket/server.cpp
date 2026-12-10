#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <iostream>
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

    string line;
    cout << "Enter operation (e.g., '+ 12 8', '/ 10 2', 'sin 30', 'cos 60', 'tan 45'): ";
    getline(cin, line);
    if (line.empty())
    {
        getline(cin, line);
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(9012);
    if (inet_pton(AF_INET, "127.0.0.1", &servAddr.sin_addr) != 1)
    {
        cerr << "Invalid IPv4 address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    if (connect(sock, reinterpret_cast<sockaddr *>(&servAddr), sizeof(servAddr)) == SOCKET_ERROR)
    {
        cerr << "connect() failed: " << WSAGetLastError() << "\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    send(sock, line.c_str(), static_cast<int>(line.size()), 0);

    char buf[256] = {0};
    int n = recv(sock, buf, sizeof(buf) - 1, 0);
    if (n > 0)
    {
        cout << "Result: " << string(buf, n) << "\n";
    }
    else
    {
        cout << "Result: \n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}