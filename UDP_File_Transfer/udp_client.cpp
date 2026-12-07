
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
using namespace std;

#pragma pack(push, 1)
struct Packet {
    uint32_t seq;
    uint16_t length;
    uint8_t flag;       // 1 = data, 2 = end, 3 = filename
    char data[1000];
};

struct Ack {
    uint32_t seq;
};
#pragma pack(pop)

// Send packet and wait for its acknowledgement.
bool sendPacket(SOCKET s, sockaddr_in& server,
                Packet& packet, uint32_t seq) {

    packet.seq = htonl(seq);

    for (int attempt = 1; attempt <= 5; attempt++) {

        int sent = sendto(
            s,
            (char*)&packet,
            sizeof(packet),
            0,
            (sockaddr*)&server,
            sizeof(server)
        );

        if (sent == SOCKET_ERROR)
            continue;

        Ack ack{};
        sockaddr_in from{};
        int fromLen = sizeof(from);

        int n = recvfrom(
            s,
            (char*)&ack,
            sizeof(ack),
            0,
            (sockaddr*)&from,
            &fromLen
        );

        if (n == sizeof(ack) &&
            from.sin_addr.s_addr == server.sin_addr.s_addr &&
            from.sin_port == server.sin_port &&
            ntohl(ack.seq) == seq) {
            return true;
        }

        cout << "ACK not received. Retrying packet "
             << seq << endl;
    }

    return false;
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    // Set ACK timeout to 1 second.
    DWORD timeout = 1000;

    setsockopt(
        clientSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)
    );

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);

    // For two computers, replace with the server's LAN IP.
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    cout << "\n===== UDP FILE TRANSFER =====" << endl;
    cout << "1. Script File (.py)" << endl;
    cout << "2. Text File (.txt)" << endl;
    cout << "3. Audio File (.mp3)" << endl;
    cout << "4. Video File (.mp4)" << endl;
    cout << "Enter choice: ";

    int choice;
    cin >> choice;

    string filename;

    switch (choice) {
        case 1: filename = "script.py"; break;
        case 2: filename = "notes.txt"; break;
        case 3: filename = "audio.mp3"; break;
        case 4: filename = "video.mp4"; break;

        default:
            cout << "Invalid choice!" << endl;
            closesocket(clientSocket);
            WSACleanup();
            return 1;
    }

    ifstream file(filename, ios::binary);

    if (!file) {
        cout << "File not found: " << filename << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    uint32_t seq = 0;
    Packet packet{};

    // Send filename.
    packet.flag = 3;
    packet.length = htons((uint16_t)filename.size());

    memcpy(packet.data, filename.data(), filename.size());

    if (!sendPacket(clientSocket, server, packet, seq++)) {
        cout << "Filename transfer failed!" << endl;
        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send file data in chunks.
    char buffer[1000];
    bool success = true;

    while (file.read(buffer, sizeof(buffer)) ||
           file.gcount() > 0) {

        packet = {};
        packet.flag = 1;
        packet.length = htons((uint16_t)file.gcount());

        memcpy(packet.data, buffer, file.gcount());

        if (!sendPacket(clientSocket, server, packet, seq++)) {
            success = false;
            break;
        }
    }

    file.close();

    // Send end-of-file packet.
    if (success) {
        packet = {};
        packet.flag = 2;
        packet.length = htons(0);

        success = sendPacket(clientSocket, server, packet, seq);
    }

    if (success)
        cout << "\nFile sent successfully: "
             << filename << endl;
    else
        cout << "\nFile transfer failed!" << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
