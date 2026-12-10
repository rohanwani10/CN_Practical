#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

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
    cout << "Enter Selective Repeat window size N: ";
    cin >> winSize;

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    DWORD timeoutMs = 1200; // 1.2s timeout in milliseconds for Winsock SO_RCVTIMEO
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               reinterpret_cast<const char *>(&timeoutMs), sizeof(timeoutMs));

    sockaddr_in peerAddr{};
    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(9008);
    if (inet_pton(AF_INET, "127.0.0.1", &peerAddr.sin_addr) != 1)
    {
        cerr << "Invalid IPv4 address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int total = static_cast<int>(bits.size());
    vector<bool> acked(total, false);
    int base = 0;

    while (base < total)
    {
        int hi = min(total, base + winSize);
        for (int i = base; i < hi; ++i)
        {
            if (!acked[i])
            {
                string pkt = "SRSEQ:" + to_string(i) + ":BIT:" + bits[i];
                sendto(sock, pkt.c_str(), static_cast<int>(pkt.size()), 0,
                       reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));
                cout << "Sent frame " << i << " (bit=" << bits[i] << ")\n";
            }
        }

        // Collect available ACKs before timeout
        while (true)
        {
            char ackBuf[64] = {0};
            int len = sizeof(peerAddr);
            int n = recvfrom(sock, ackBuf, sizeof(ackBuf) - 1, 0,
                             reinterpret_cast<sockaddr *>(&peerAddr), &len);
            if (n <= 0)
                break;

            string ack(ackBuf, n); // ACK:<seq>
            if (ack.rfind("ACK:", 0) == 0)
            {
                int s = stoi(ack.substr(4));
                if (s >= 0 && s < total)
                {
                    acked[s] = true;
                    cout << "Received ACK for frame " << s << "\n";
                }
            }
        }

        while (base < total && acked[base])
            ++base;
    }

    sendto(sock, "END", 3, 0,
           reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));

    closesocket(sock);
    WSACleanup();
    return 0;
}