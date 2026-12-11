#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

vector<int> encodeHamming(const vector<int> &d)
{
    int m = static_cast<int>(d.size());
    int r = 0;
    while ((1 << r) < (m + r + 1))
        ++r;

    // Creating data with parity bits
    vector<int> code(m + r + 1, 0); // 1-indexed
    int j = 0;
    for (int i = 1; i <= m + r; ++i)
    {
        if ((i & (i - 1)) == 0)
        {
            code[i] = 0; // parity placeholder
        }
        else
        {
            code[i] = d[j++];
        }
    }

    for (int p = 0; p < r; ++p)
    {
        int parityPos = 1 << p;
        int parityVal = 0;
        for (int i = 1; i <= m + r; ++i)
        {
            if (i & parityPos)
                parityVal ^= code[i];
        }
        code[parityPos] = parityVal;
    }

    return vector<int>(code.begin() + 1, code.end());
}

int main()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    string bitStr;
    cout << "Enter data bits (e.g., 1011 or 7/8 bits): ";
    cin >> bitStr;

    vector<int> dataBits;
    for (char c : bitStr)
    {
        if (c != '0' && c != '1')
        {
            cerr << "Only bits 0 and 1 are allowed.\n";
            WSACleanup();
            return 1;
        }
        dataBits.push_back(c - '0');
    }

    vector<int> codeword = encodeHamming(dataBits);
    string payload;
    for (int b : codeword)
        payload += char('0' + b);

    int errPos;
    cout << "Enter bit position (1 to " << payload.size() << ") to flip for error test, or 0 for no error: ";
    cin >> errPos;
    if (errPos >= 1 && errPos <= static_cast<int>(payload.size()))
    {
        payload[errPos - 1] = (payload[errPos - 1] == '0') ? '1' : '0';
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
    servAddr.sin_port = htons(9004);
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

    send(sock, payload.c_str(), static_cast<int>(payload.size()), 0);
    cout << "Sent Hamming frame over socket: " << payload << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}