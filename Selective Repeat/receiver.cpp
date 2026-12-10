#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <map>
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

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in localAddr{}, senderAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_addr.s_addr = INADDR_ANY;
    localAddr.sin_port = htons(9008);

    if (bind(sock, reinterpret_cast<sockaddr *>(&localAddr), sizeof(localAddr)) == SOCKET_ERROR)
    {
        cerr << "bind() failed: " << WSAGetLastError() << "\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Selective Repeat receiver listening on port 9008...\n";

    int expected = 0;
    map<int, char> buffer;
    string outBits;

    while (true)
    {
        char buf[64] = {0};
        int len = sizeof(senderAddr);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0,
                         reinterpret_cast<sockaddr *>(&senderAddr), &len);
        if (n <= 0)
            continue;

        string pkt(buf, n);
        if (pkt == "END")
            break;

        size_t p1 = pkt.find(':');
        size_t p2 = pkt.find(':', p1 + 1);
        if (p1 == string::npos || p2 == string::npos)
            continue;

        int seq = stoi(pkt.substr(p1 + 1, p2 - p1 - 1));
        char bit = pkt.back();

        if (seq >= expected)
        {
            buffer[seq] = bit;
            cout << "Buffered frame " << seq << " (bit=" << bit << ")\n";
            while (buffer.count(expected))
            {
                outBits += buffer[expected];
                buffer.erase(expected);
                ++expected;
            }
        }

        string ack = "ACK:" + to_string(seq);
        sendto(sock, ack.c_str(), static_cast<int>(ack.size()), 0,
               reinterpret_cast<const sockaddr *>(&senderAddr), len);
    }

    cout << "Deliverable bit stream: " << outBits << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}