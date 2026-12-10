#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <atomic>
#include <iostream>
#include <string>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

void recvLoop(SOCKET sock, atomic<bool> &running)
{
    char buf[1024];
    while (running)
    {
        int n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0)
        {
            running = false;
            break;
        }
        buf[n] = '\0';
        cout << "\n[Peer]: " << buf << "\n> " << flush;
    }
}

void sendLoop(SOCKET sock, atomic<bool> &running)
{
    string line;
    while (running && getline(cin, line))
    {
        if (line == "/quit")
        {
            running = false;
            shutdown(sock, SD_BOTH);
            break;
        }
        send(sock, line.c_str(), static_cast<int>(line.size()), 0);
        cout << "> " << flush;
    }
}

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        cerr << "Usage:\n  " << argv[0] << " server <port>\n  " << argv[0] << " client <ip> <port>\n";
        return 1;
    }

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    string mode = argv[1];
    SOCKET peerSock = INVALID_SOCKET;
    SOCKET listenSock = INVALID_SOCKET;

    if (mode == "server")
    {
        int port = stoi(argv[2]);
        listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (listenSock == INVALID_SOCKET)
        {
            cerr << "socket() failed: " << WSAGetLastError() << "\n";
            WSACleanup();
            return 1;
        }

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);

        if (bind(listenSock, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == SOCKET_ERROR)
        {
            cerr << "bind() failed: " << WSAGetLastError() << "\n";
            closesocket(listenSock);
            WSACleanup();
            return 1;
        }

        if (listen(listenSock, 1) == SOCKET_ERROR)
        {
            cerr << "listen() failed: " << WSAGetLastError() << "\n";
            closesocket(listenSock);
            WSACleanup();
            return 1;
        }

        cout << "TCP Chat server listening on " << port << "...\n";
        peerSock = accept(listenSock, nullptr, nullptr);
        if (peerSock == INVALID_SOCKET)
        {
            cerr << "accept() failed: " << WSAGetLastError() << "\n";
            closesocket(listenSock);
            WSACleanup();
            return 1;
        }
    }
    else if (mode == "client" && argc >= 4)
    {
        string ip = argv[2];
        int port = stoi(argv[3]);
        peerSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (peerSock == INVALID_SOCKET)
        {
            cerr << "socket() failed: " << WSAGetLastError() << "\n";
            WSACleanup();
            return 1;
        }

        sockaddr_in servAddr{};
        servAddr.sin_family = AF_INET;
        servAddr.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &servAddr.sin_addr) != 1)
        {
            cerr << "Invalid IPv4 address.\n";
            closesocket(peerSock);
            WSACleanup();
            return 1;
        }

        if (connect(peerSock, reinterpret_cast<sockaddr *>(&servAddr), sizeof(servAddr)) == SOCKET_ERROR)
        {
            cerr << "connect() failed: " << WSAGetLastError() << "\n";
            closesocket(peerSock);
            WSACleanup();
            return 1;
        }
    }
    else
    {
        cerr << "Invalid arguments.\n";
        WSACleanup();
        return 1;
    }

    atomic<bool> running(true);
    cout << "Connected! Type /quit to exit.\n> " << flush;
    thread rt(recvLoop, peerSock, ref(running));
    thread st(sendLoop, peerSock, ref(running));

    st.join();
    running = false;
    closesocket(peerSock);
    if (rt.joinable())
        rt.join();
    if (listenSock != INVALID_SOCKET)
        closesocket(listenSock);

    WSACleanup();
    return 0;
}