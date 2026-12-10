#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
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

    string ip, path;
    cout << "Enter receiver IP: ";
    cin >> ip;
    cout << "Enter audio/video file path: ";
    cin >> path;

    ifstream in(path, ios::binary | ios::ate);
    if (!in)
    {
        cerr << "Cannot open media file.\n";
        WSACleanup();
        return 1;
    }
    uint64_t size = static_cast<uint64_t>(in.tellg());
    in.seekg(0);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(9013);
    if (inet_pton(AF_INET, ip.c_str(), &servAddr.sin_addr) != 1)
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

    uint64_t netSize = htonl(size);
    send(sock, reinterpret_cast<const char *>(&netSize), sizeof(netSize), 0);

    char buf[8192];
    while (in)
    {
        in.read(buf, sizeof(buf));
        streamsize r = in.gcount();
        if (r > 0)
        {
            send(sock, buf, static_cast<int>(r), 0);
        }
    }

    cout << "Media transfer complete.\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}