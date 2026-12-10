#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <atomic>
#include <iostream>
#include <string>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

void udpRecvThread(SOCKET sock, atomic<bool> &running)
{
    char buf[1024];
    sockaddr_in from{};
    while (running)
    {
        int len = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0,
                         reinterpret_cast<sockaddr *>(&from), &len);
        if (n > 0)
        {
            buf[n] = '\0';
            cout << "\n[UDP Peer]: " << buf << "\n> " << flush;
        }
        else if (!running)
        {
            break;
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc < 4)
    {
        cerr << "Usage: " << argv[0] << " <local_port> <peer_ip> <peer_port>\n";
        return 1;
    }

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    int localPort = stoi(argv[1]);
    string peerIp = argv[2];
    int peerPort = stoi(argv[3]);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
    {
        cerr << "socket() failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in localAddr{}, peerAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_addr.s_addr = INADDR_ANY;
    localAddr.sin_port = htons(localPort);

    if (bind(sock, reinterpret_cast<sockaddr *>(&localAddr), sizeof(localAddr)) == SOCKET_ERROR)
    {
        cerr << "bind() failed: " << WSAGetLastError() << "\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(peerPort);
    if (inet_pton(AF_INET, peerIp.c_str(), &peerAddr.sin_addr) != 1)
    {
        cerr << "Invalid peer IPv4 address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    atomic<bool> running(true);
    thread rx(udpRecvThread, sock, ref(running));

    string line;
    cout << "UDP chat ready on port " << localPort << " -> " << peerIp << ":" << peerPort << "\n> " << flush;
    while (getline(cin, line))
    {
        if (line == "/quit")
        {
            running = false;
            break;
        }
        sendto(sock, line.c_str(), static_cast<int>(line.size()), 0,
               reinterpret_cast<const sockaddr *>(&peerAddr), sizeof(peerAddr));
        cout << "> " << flush;
    }

    running = false;
    closesocket(sock);
    if (rx.joinable())
        rx.join();
    WSACleanup();
    return 0;
}