#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <cstdint>
#include <fstream>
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
    addr.sin_port = htons(9011);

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

    cout << "TCP Server waiting on port 9011...\n";

    SOCKET clientFd = accept(serverFd, nullptr, nullptr);
    if (clientFd == INVALID_SOCKET)
    {
        cerr << "accept() failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    // 1. Say Hello exchange
    char helloBuf[256] = {0};
    int n = recv(clientFd, helloBuf, sizeof(helloBuf) - 1, 0);
    if (n > 0)
    {
        cout << "Client says: " << string(helloBuf, n) << "\n";
    }
    string reply = "Hello from C++ TCP Server!";
    send(clientFd, reply.c_str(), static_cast<int>(reply.size()), 0);

    // 2. Receive file size then file bytes
    uint64_t netSize = 0;
    int hdrGot = recv(clientFd, reinterpret_cast<char *>(&netSize), sizeof(netSize), MSG_WAITALL);
    if (hdrGot != sizeof(netSize))
    {
        cerr << "Failed to receive file size header.\n";
        closesocket(clientFd);
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }
    uint64_t fileSize = ntohl(netSize);

    ofstream out("received_tcp_file.bin", ios::binary);
    uint64_t remaining = fileSize;
    char fileBuf[4096];
    while (remaining > 0)
    {
        int chunk = static_cast<int>(min<uint64_t>(sizeof(fileBuf), remaining));
        int r = recv(clientFd, fileBuf, chunk, 0);
        if (r <= 0)
            break;
        out.write(fileBuf, r);
        remaining -= static_cast<uint64_t>(r);
    }

    cout << "Received file (" << (fileSize - remaining) << " bytes) -> received_tcp_file.bin\n";

    closesocket(clientFd);
    closesocket(serverFd);
    WSACleanup();
    return 0;
}