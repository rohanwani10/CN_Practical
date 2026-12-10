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
    addr.sin_port = htons(9004);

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

    cout << "Hamming receiver listening on port 9004...\n";

    SOCKET clientFd = accept(serverFd, nullptr, nullptr);
    if (clientFd == INVALID_SOCKET)
    {
        cerr << "accept() failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    char buf[1024] = {0};
    int n = recv(clientFd, buf, sizeof(buf) - 1, 0);
    string rx(buf, max(0, n));

    int len = static_cast<int>(rx.size());
    int r = 0;
    while ((1 << r) <= len)
        ++r;

    int syndrome = 0;
    for (int p = 0; p < r; ++p)
    {
        int parityPos = 1 << p;
        int parityVal = 0;
        for (int i = 1; i <= len; ++i)
        {
            if (i & parityPos)
            {
                parityVal ^= (rx[i - 1] - '0');
            }
        }
        if (parityVal != 0)
            syndrome += parityPos;
    }

    cout << "Received frame: " << rx << "\n";
    if (syndrome == 0)
    {
        cout << "No single-bit error detected.\n";
    }
    else
    {
        cout << "Error detected at 1-based position: " << syndrome << "\n";
        if (syndrome >= 1 && syndrome <= len)
        {
            rx[syndrome - 1] = (rx[syndrome - 1] == '0') ? '1' : '0';
            cout << "Corrected frame: " << rx << "\n";
        }
    }

    closesocket(clientFd);
    closesocket(serverFd);
    WSACleanup();
    return 0;
}