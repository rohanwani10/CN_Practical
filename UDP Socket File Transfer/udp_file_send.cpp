#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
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

    string ip, filePath, outName;
    cout << "Enter receiver IP: ";
    cin >> ip;
    cout << "Enter source file path (script/text/audio/video): ";
    cin >> filePath;
    cout << "Enter target filename at receiver: ";
    cin >> outName;

    ifstream in(filePath, ios::binary);
    if (!in)
    {
        cerr << "Failed to open input file.\n";
        WSACleanup();
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in peerAddr{};
    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(9014);
    if (inet_pton(AF_INET, ip.c_str(), &peerAddr.sin_addr) != 1)
    {
        cerr << "Invalid IPv4 address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    string startHdr = "START:" + outName;
    sendto(sock, startHdr.c_str(), static_cast<int>(startHdr.size()), 0,
           reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));

    char chunk[1200];
    while (in)
    {
        in.read(chunk, sizeof(chunk));
        streamsize got = in.gcount();
        if (got > 0)
        {
            sendto(sock, chunk, static_cast<int>(got), 0,
                   reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));
            Sleep(1); // ~1ms pacing for packet capture clarity on Windows
        }
    }

    string endHdr = "ENDFILE";
    sendto(sock, endHdr.c_str(), static_cast<int>(endHdr.size()), 0,
           reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));
    cout << "Sent " << outName << " via UDP.\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}