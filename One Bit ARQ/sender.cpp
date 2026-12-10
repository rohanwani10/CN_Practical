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

    string bits;
    cout << "Enter bit stream to send (e.g., 10110): ";
    cin >> bits;

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    DWORD timeoutMs = 2000; // 2-second timeout in milliseconds
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               reinterpret_cast<const char *>(&timeoutMs), sizeof(timeoutMs));

    sockaddr_in peerAddr{};
    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(9006);
    if (inet_pton(AF_INET, "127.0.0.1", &peerAddr.sin_addr) != 1)
    {
        cerr << "Invalid IPv4 address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    int seq = 0;
    size_t idx = 0;
    while (idx < bits.size())
    {
        string pkt = string(1, char('0' + seq)) + ":" + bits[idx];
        sendto(sock, pkt.c_str(), static_cast<int>(pkt.size()), 0,
               reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));
        cout << "Sent packet [" << pkt << "]\n";

        char ackBuf[64] = {0};
        int len = sizeof(peerAddr);
        int n = recvfrom(sock, ackBuf, sizeof(ackBuf) - 1, 0,
                         reinterpret_cast<sockaddr *>(&peerAddr), &len);
        if (n <= 0)
        {
            cout << "Timeout waiting for ACK " << seq << " - retransmitting...\n";
            continue;
        }

        string ack(ackBuf, n);
        cout << "Received " << ack << "\n";
        if (ack == "ACK:" + to_string(1 - seq) || ack == "ACK:" + to_string(seq))
        {
            seq = 1 - seq;
            ++idx;
        }
    }

    sendto(sock, "END", 3, 0,
           reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));

    closesocket(sock);
    WSACleanup();
    return 0;
}
