#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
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
    addr.sin_port = htons(9005);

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

    cout << "CRC receiver listening on port 9005...\n";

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
    string msg(buf, max(0, n));

    size_t sep = msg.find('|');
    if (sep == string::npos)
    {
        cerr << "Malformed payload received.\n";
        closesocket(clientFd);
        closesocket(serverFd);
        WSACleanup();
        return 1;
    }

    string polyBits = msg.substr(0, sep);
    string frame = msg.substr(sep + 1);

    string rem = xorDivRemainder(frame, polyBits);
    cout << "Received frame: " << frame << " | Remainder: " << rem << "\n";
    if (rem.find('1') == string::npos)
    {
        cout << "Result: No CRC error detected.\n";
    }
    else
    {
        cout << "Result: CRC error detected! Retransmission required.\n";
        int value = std::stoi(rem, nullptr, 2);
        cout << "Value: " << value << endl;
    }

    closesocket(clientFd);
    closesocket(serverFd);
    WSACleanup();
    return 0;
}