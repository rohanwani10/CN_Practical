#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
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
    localAddr.sin_port = htons(9006);

    if (bind(sock, reinterpret_cast<sockaddr *>(&localAddr), sizeof(localAddr)) == SOCKET_ERROR)
    {
        cerr << "bind() failed: " << WSAGetLastError() << "\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "One-Bit ARQ receiver listening on port 9006...\n";

    int expectedSeq = 0;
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
        if (pkt.size() < 3)
            continue;

        int seq = pkt[0] - '0';
        char bit = pkt[2];

        if (seq == expectedSeq)
        {
            outBits += bit;
            cout << "Accepted seq=" << seq << " bit=" << bit << "\n";
            expectedSeq = 1 - expectedSeq;
        }
        else
        {
            cout << "Duplicate seq=" << seq << " ignored\n";
        }

        string ack = "ACK:" + to_string(expectedSeq);
        sendto(sock, ack.c_str(), static_cast<int>(ack.size()), 0,
               reinterpret_cast<const sockaddr *>(&senderAddr), len);
    }

    cout << "Reassembled bit stream: " << outBits << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
