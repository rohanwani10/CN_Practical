#include <arpa/inet.h>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

string formatMac(const uint8_t *m)
{
    ostringstream oss;
    oss << hex << setfill('0');
    for (int i = 0; i < 6; ++i)
    {
        oss << setw(2) << (int)m[i] << (i < 5 ? ":" : "");
    }
    return oss.str();
}

int main()
{
    string hexInput;
    cout << "Paste hex bytes of frame (Ethernet + IPv4 + TCP/UDP, spaces allowed): ";
    cin.ignore();
    getline(cin, hexInput);

    vector<uint8_t> pkt;
    istringstream iss(hexInput);
    string byteStr;
    while (iss >> byteStr)
    {
        pkt.push_back(static_cast<uint8_t>(stoul(byteStr, nullptr, 16)));
    }

    if (pkt.size() < 14 + 20)
    {
        cerr << "Packet too short for Ethernet + IPv4 headers.\n";
        return 1;
    }

    // Ethernet header (14 bytes)
    uint16_t etherType = ntohs(*reinterpret_cast<const uint16_t *>(&pkt[12]));
    cout << "\n[Ethernet Header]\n";
    cout << "  Dst MAC: " << formatMac(&pkt[0]) << "\n";
    cout << "  Src MAC: " << formatMac(&pkt[6]) << "\n";
    cout << "  EtherType: 0x" << hex << setw(4) << setfill('0') << etherType << dec << "\n";

    if (etherType != 0x0800)
    {
        cout << "Non-IPv4 EtherType; stopping L3/L4 parse.\n";
        return 0;
    }

    // IPv4 header
    const uint8_t *ip = &pkt[14];
    size_t ipAvail = pkt.size() - 14;
    uint8_t version = ip[0] >> 4;
    uint8_t ihlBytes = (ip[0] & 0x0F) * 4;
    uint16_t totalLen = ntohs(*reinterpret_cast<const uint16_t *>(&ip[2]));
    uint8_t ttl = ip[8];
    uint8_t proto = ip[9];

    in_addr srcIp{}, dstIp{};
    srcIp.s_addr = *reinterpret_cast<const uint32_t *>(&ip[12]);
    dstIp.s_addr = *reinterpret_cast<const uint32_t *>(&ip[16]);

    cout << "\n[IPv4 Header]\n";
    cout << "  Version: " << (int)version << " | Header Len: " << (int)ihlBytes
         << " bytes | Total Len: " << totalLen << "\n";
    cout << "  TTL: " << (int)ttl << " | Protocol: " << (int)proto << "\n";
    cout << "  Src IP: " << inet_ntoa(srcIp) << " -> Dst IP: " << inet_ntoa(dstIp) << "\n";

    if (ipAvail < ihlBytes)
        return 0;
    const uint8_t *l4 = ip + ihlBytes;
    size_t l4Avail = pkt.size() - (14 + ihlBytes);

    if (proto == 6 && l4Avail >= 20)
    {
        uint16_t sport = ntohs(*reinterpret_cast<const uint16_t *>(&l4[0]));
        uint16_t dport = ntohs(*reinterpret_cast<const uint16_t *>(&l4[2]));
        uint32_t seq = ntohl(*reinterpret_cast<const uint32_t *>(&l4[4]));
        uint32_t ack = ntohl(*reinterpret_cast<const uint32_t *>(&l4[8]));
        uint8_t tcpHdrLen = (l4[12] >> 4) * 4;
        uint8_t flags = l4[13];
        uint16_t win = ntohs(*reinterpret_cast<const uint16_t *>(&l4[14]));

        cout << "\n[TCP Header]\n";
        cout << "  Src Port: " << sport << " -> Dst Port: " << dport << "\n";
        cout << "  Seq: " << seq << " | Ack: " << ack << " | Hdr Len: " << (int)tcpHdrLen << "B\n";
        cout << "  Flags Byte: 0x" << hex << (int)flags << dec << " | Window: " << win << "\n";
    }
    else if (proto == 17 && l4Avail >= 8)
    {
        uint16_t sport = ntohs(*reinterpret_cast<const uint16_t *>(&l4[0]));
        uint16_t dport = ntohs(*reinterpret_cast<const uint16_t *>(&l4[2]));
        uint16_t ulen = ntohs(*reinterpret_cast<const uint16_t *>(&l4[4]));

        cout << "\n[UDP Header]\n";
        cout << "  Src Port: " << sport << " -> Dst Port: " << dport
             << " | UDP Length: " << ulen << "\n";
    }

    return 0;
}