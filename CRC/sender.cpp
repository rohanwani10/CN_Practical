#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

string xorDivRemainder(string dividend, const string &divisor)
{
    int n = static_cast<int>(divisor.size());
    for (size_t i = 0; i + n <= dividend.size(); ++i)
    {
        if (dividend[i] == '1')
        {
            for (int j = 0; j < n; ++j)
            {
                dividend[i + j] = (dividend[i + j] == divisor[j]) ? '0' : '1';
            }
        }
    }
    return dividend.substr(dividend.size() - (n - 1));
}

int main()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    string dataBits, polyBits;
    cout << "Enter data bits: ";
    cin >> dataBits;
    cout << "Enter generator polynomial bits (e.g., 1101): ";
    cin >> polyBits;

    int deg = static_cast<int>(polyBits.size()) - 1;
    string padded = dataBits + string(deg, '0');
    string crc = xorDivRemainder(padded, polyBits);
    string frame = dataBits + crc;

    int flipIdx;
    cout << "Enter 0-based bit index to corrupt in frame (" << frame << "), or -1 for clean: ";
    cin >> flipIdx;
    if (flipIdx >= 0 && flipIdx < static_cast<int>(frame.size()))
    {
        frame[flipIdx] = (frame[flipIdx] == '0') ? '1' : '0';
    }

    string msg = polyBits + "|" + frame;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(9005);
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

    send(sock, msg.c_str(), static_cast<int>(msg.size()), 0);
    cout << "Sent payload over socket: " << msg << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}