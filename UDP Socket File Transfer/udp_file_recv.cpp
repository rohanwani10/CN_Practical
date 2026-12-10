#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <fstream>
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
    localAddr.sin_port = htons(9014);

    if (bind(sock, reinterpret_cast<sockaddr *>(&localAddr), sizeof(localAddr)) == SOCKET_ERROR)
    {
        cerr << "bind() failed: " << WSAGetLastError() << "\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "UDP File Receiver listening on port 9014...\n";

    ofstream out;
    bool openFile = false;

    while (true)
    {
        char buf[1500];
        int len = sizeof(senderAddr);
        int n = recvfrom(sock, buf, sizeof(buf), 0,
                         reinterpret_cast<sockaddr *>(&senderAddr), &len);
        if (n <= 0)
            continue;

        string msg(buf, n);
        if (msg.rfind("START:", 0) == 0)
        {
            string fname = msg.substr(6);
            if (out.is_open())
                out.close();
            out.open("udp_" + fname, ios::binary);
            openFile = out.is_open();
            cout << "Starting file: udp_" << fname << "\n";
        }
        else if (msg == "ENDFILE")
        {
            if (out.is_open())
                out.close();
            openFile = false;
            cout << "Completed file transfer.\n";
        }
        else if (openFile)
        {
            out.write(buf, n);
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}