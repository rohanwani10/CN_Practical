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

    string serverIp, filePath;
    cout << "Enter server IP (e.g., 127.0.0.1): ";
    cin >> serverIp;
    cout << "Enter path to file to send: ";
    cin >> filePath;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(9011);
    if (inet_pton(AF_INET, serverIp.c_str(), &servAddr.sin_addr) != 1)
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

    // 1. Say Hello
    string hello = "Hello from C++ TCP Client!";
    send(sock, hello.c_str(), static_cast<int>(hello.size()), 0);
    char buf[256] = {0};
    int n = recv(sock, buf, sizeof(buf) - 1, 0);
    if (n > 0)
    {
        cout << "Server says: " << string(buf, n) << "\n";
    }

    // 2. Send file
    ifstream in(filePath, ios::binary | ios::ate);
    if (!in)
    {
        cerr << "Failed to open file.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    uint64_t fileSize = static_cast<uint64_t>(in.tellg());
    in.seekg(0);

    uint64_t netSize = htonl(fileSize);
    send(sock, reinterpret_cast<const char *>(&netSize), sizeof(netSize), 0);

    char fbuf[4096];
    while (in)
    {
        in.read(fbuf, sizeof(fbuf));
        streamsize got = in.gcount();
        if (got > 0)
        {
            send(sock, fbuf, static_cast<int>(got), 0);
        }
    }
    cout << "File sent successfully.\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}