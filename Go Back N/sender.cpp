#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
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

    string bits;
    int winSize;
    cout << "Enter bit stream: ";
    cin >> bits;
    cout << "Enter Go-Back-N window size N: ";
    cin >> winSize;

    if (winSize <= 0)
    {
        cerr << "Window size must be positive.\n";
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

    DWORD timeoutMs = 1200; // 1.2s timeout for base frame ACK
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               reinterpret_cast<const char *>(&timeoutMs), sizeof(timeoutMs));

    sockaddr_in peerAddr{};
    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(9007);
    if (inet_pton(AF_INET, "127.0.0.1", &peerAddr.sin_addr) != 1)
    {
        cerr << "Invalid IPv4 address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int total = static_cast<int>(bits.size());
    int base = 0;
    int nextSeq = 0;

    while (base < total)
    {
        while (nextSeq < total && nextSeq < base + winSize)
        {
            string pkt = "GBNSEQ:" + to_string(nextSeq) + ":BIT:" + bits[nextSeq];
            sendto(sock, pkt.c_str(), static_cast<int>(pkt.size()), 0,
                   reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));
            cout << "Sent frame " << nextSeq << " (bit=" << bits[nextSeq] << ")\n";
            ++nextSeq;
        }

        char ackBuf[64] = {0};
        int len = sizeof(peerAddr);
        int n = recvfrom(sock, ackBuf, sizeof(ackBuf) - 1, 0,
                         reinterpret_cast<sockaddr *>(&peerAddr), &len);

        if (n <= 0)
        {
            // Timeout: go back to base and retransmit window
            cout << "Timeout waiting for cumulative ACK at base=" << base
                 << " - going back to " << base << "...\n";
            nextSeq = base;
            continue;
        }

        string ack(ackBuf, n);
        // Cumulative ACK format: CUMACK:<next_expected_seq>
        if (ack.rfind("CUMACK:", 0) == 0)
        {
            int ackedUntil = stoi(ack.substr(7));
            if (ackedUntil > base)
            {
                base = min(total, ackedUntil);
                if (nextSeq < base)
                    nextSeq = base;
                cout << "Received cumulative ACK -> window base moved to " << base << "\n";
            }
        }
    }

    sendto(sock, "END", 3, 0,
           reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));

    closesocket(sock);
    WSACleanup();
    return 0;
}