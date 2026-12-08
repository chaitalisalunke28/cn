
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>
#include <algorithm>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 6001
#define WINDOW_SIZE 4
#define BUFFER_SIZE 64

bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;

    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }

    return true;
}

bool recvAll(SOCKET s, char* data, int len) {
    int received = 0;

    while (received < len) {
        int n = recv(s, data + received, len - received, 0);
        if (n <= 0) return false;
        received += n;
    }

    return true;
}

int main(int argc, char* argv[]) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    const char* serverIP = "127.0.0.1";

    if (argc >= 2) {
        serverIP = argv[1];
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, serverIP, &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to receiver!\n";

    int totalFrames;

    cout << "Enter total number of frames: ";
    cin >> totalFrames;

    if (totalFrames <= 0) {
        cout << "Invalid number of frames.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (!sendAll(clientSocket, (char*)&totalFrames, sizeof(totalFrames))) {
        cout << "Failed to send frame count.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    int base = 0;

    while (base < totalFrames) {
        int nextSeq = min(base + WINDOW_SIZE, totalFrames);
        int batchCount = nextSeq - base;

        cout << "\nSending window:\n";

        for (int i = base; i < nextSeq; i++) {
            char frame[BUFFER_SIZE] = {};
            snprintf(frame, BUFFER_SIZE, "Frame_%d", i);

            cout << "Sending Frame " << i << endl;

            if (!sendAll(clientSocket, (char*)&i, sizeof(i)) ||
                !sendAll(clientSocket, frame, BUFFER_SIZE)) {
                cout << "Send failed!\n";
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }
        }

        int receivedACKs = 0;

        while (receivedACKs < batchCount) {
            fd_set readSet;
            FD_ZERO(&readSet);
            FD_SET(clientSocket, &readSet);

            timeval timeout{};
            timeout.tv_sec = 3;
            timeout.tv_usec = 0;

            int result = select(0, &readSet, NULL, NULL, &timeout);

            if (result == 0) {
                cout << "\nTimeout! Retransmitting outstanding frames.\n";
                break;
            }

            if (result == SOCKET_ERROR) {
                cout << "Select error!\n";
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            int ack;

            if (!recvAll(clientSocket, (char*)&ack, sizeof(ack))) {
                cout << "ACK receive failed!\n";
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }

            cout << "Received ACK " << ack << endl;

            if (ack > base && ack <= nextSeq) {
                base = ack;
            }

            receivedACKs++;
        }
    }

    cout << "\nAll frames transmitted successfully!\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
//g++ receiver.cpp -o receiver.exe -lws2_32
//g++ sender.cpp -o sender.exe -lws2_32
//.\receiver.exe 2
//.\sender.exe
//tcp.port == 6001