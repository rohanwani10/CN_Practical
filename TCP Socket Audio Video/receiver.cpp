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

    string outName;
    cout << "Enter output filename (e.g., out_audio.mp3 or out_video.mp4): ";
    cin >> outName;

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
    addr.sin_port = htons(9013);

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

    cout << "Media receiver listening on port 9013...\n";

    SOCKET clientFd = accept(serverFd, nullptr, nullptr);
    if (clientFd == INVALID_SOCKET)
    {
        cerr << "accept() failed: " << WSAGetLastError() << "\n";
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    uint64_t netSize = 0;
    int hdrGot = recv(clientFd, reinterpret_cast<char *>(&netSize), sizeof(netSize), MSG_WAITALL);
    if (hdrGot != sizeof(netSize))
    {
        cerr << "Failed to receive full file size header.\n";
        closesocket(clientFd);
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }
    uint64_t totalBytes = ntohl(netSize);

    ofstream out(outName, ios::binary);
    char buf[8192];
    uint64_t rem = totalBytes;
    while (rem > 0)
    {
        int ask = static_cast<int>(min<uint64_t>(sizeof(buf), rem));
        int got = recv(clientFd, buf, ask, 0);
        if (got <= 0)
            break;
        out.write(buf, got);
        rem -= static_cast<uint64_t>(got);
    }

    cout << "Saved " << (totalBytes - rem) << " bytes to " << outName << "\n";

    closesocket(clientFd);
    closesocket(serverFd);
    WSACleanup();
    return 0;
}