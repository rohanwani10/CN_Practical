#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

void urlToIp(const string &host)
{
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo *res = nullptr;
    int status = getaddrinfo(host.c_str(), nullptr, &hints, &res);
    if (status != 0 || !res)
    {
        cerr << "Forward DNS lookup failed for " << host << " (WSA error: " << WSAGetLastError() << ")\n";
        return;
    }

    char ipStr[INET_ADDRSTRLEN];
    sockaddr_in *ipv4 = reinterpret_cast<sockaddr_in *>(res->ai_addr);
    if (inet_ntop(AF_INET, &(ipv4->sin_addr), ipStr, sizeof(ipStr)) != nullptr)
    {
        cout << "URL/Host: " << host << " -> IPv4: " << ipStr << "\n";
    }

    freeaddrinfo(res);
}

void ipToUrl(const string &ip)
{
    sockaddr_in sa{};
    sa.sin_family = AF_INET;
    if (inet_pton(AF_INET, ip.c_str(), &(sa.sin_addr)) != 1)
    {
        cerr << "Invalid IPv4 address format.\n";
        return;
    }

    char host[NI_MAXHOST];
    int status = getnameinfo(reinterpret_cast<const sockaddr *>(&sa), sizeof(sa),
                             host, sizeof(host), nullptr, 0, NI_NAMEREQD);
    if (status != 0)
    {
        cerr << "Reverse DNS lookup failed for " << ip << " (WSA error: " << WSAGetLastError() << ")\n";
        return;
    }

    cout << "IPv4: " << ip << " -> Hostname/URL: " << host << "\n";
}

int main()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cerr << "WSAStartup failed.\n";
        return 1;
    }

    int choice;
    string input;
    cout << "1. URL to IP\n2. IP to URL\nChoice: ";
    cin >> choice;
    cout << "Enter URL or IP: ";
    cin >> input;

    if (choice == 1)
    {
        urlToIp(input);
    }
    else if (choice == 2)
    {
        ipToUrl(input);
    }
    else
    {
        cout << "Invalid choice.\n";
    }

    WSACleanup();
    return 0;
}