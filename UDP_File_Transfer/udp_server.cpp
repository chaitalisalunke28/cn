
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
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

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{}, clientAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed! Error: "
             << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP Server waiting for file..." << endl;

    int clientLen = sizeof(clientAddr);
    uint32_t expectedSeq = 0;

    ofstream file;
    string outputName;
    bool finished = false;

    while (!finished) {
        Packet packet{};

        int bytes = recvfrom(
            serverSocket,
            (char*)&packet,
            sizeof(packet),
            0,
            (sockaddr*)&clientAddr,
            &clientLen
        );

        if (bytes == SOCKET_ERROR) {
            cout << "Receive error: "
                 << WSAGetLastError() << endl;
            continue;
        }

        cout << "\nPacket received from client!" << endl;
        cout << "Bytes received: " << bytes << endl;

        if (bytes < 7) {
            cout << "Invalid packet!" << endl;
            continue;
        }

        uint32_t seq = ntohl(packet.seq);
        uint16_t length = ntohs(packet.length);

        cout << "Sequence: " << seq << endl;
        cout << "Length: " << length << endl;
        cout << "Flag: " << (int)packet.flag << endl;

        if (length > 1000 || bytes < 7 + length) {
            cout << "Invalid packet length!" << endl;
            continue;
        }

        // Process expected packet only.
        if (seq == expectedSeq) {

            if (packet.flag == 3) {
                string originalName(packet.data, length);

                // Remove directory path for safety.
                size_t pos = originalName.find_last_of("/\\");
                if (pos != string::npos)
                    originalName = originalName.substr(pos + 1);

                outputName = "received_" + originalName;

                file.open(outputName, ios::binary);

                if (!file) {
                    cout << "Cannot create output file!" << endl;
                    break;
                }

                cout << "Receiving file: "
                     << originalName << endl;

                expectedSeq++;
            }

            else if (packet.flag == 1) {
                if (file.is_open()) {
                    file.write(packet.data, length);
                    expectedSeq++;
                }
            }

            else if (packet.flag == 2) {
                if (file.is_open())
                    file.close();

                cout << "\nFile received successfully: "
                     << outputName << endl;

                expectedSeq++;
                finished = true;
            }
        }
        else {
            cout << "Duplicate or out-of-order packet!" << endl;
        }

        // Send acknowledgement.
        Ack ack{};

        uint32_t ackSeq;

        if (seq < expectedSeq)
            ackSeq = seq;
        else if (expectedSeq > 0)
            ackSeq = expectedSeq - 1;
        else
            ackSeq = UINT32_MAX;

        ack.seq = htonl(ackSeq);

        int sent = sendto(
            serverSocket,
            (char*)&ack,
            sizeof(ack),
            0,
            (sockaddr*)&clientAddr,
            clientLen
        );

        if (sent == SOCKET_ERROR) {
            cout << "ACK send failed! Error: "
                 << WSAGetLastError() << endl;
        }
        else {
            cout << "ACK sent for packet: "
                 << ackSeq << endl;
        }
    }

    if (file.is_open())
        file.close();

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
