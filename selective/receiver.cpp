
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <cstring>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 6002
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

    int lossFrame = -1;
    if (argc >= 2) {
        lossFrame = atoi(argv[1]);
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 1);

    cout << "Receiver waiting for connection...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Sender connected!\n\n";

    int totalFrames;

    if (!recvAll(clientSocket, (char*)&totalFrames, sizeof(totalFrames))) {
        cout << "Failed to receive frame count.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    vector<bool> received(totalFrames, false);

    int base = 0;
    int count = 0;
    bool lossDone = false;

    while (count < totalFrames) {
        int seq;
        char frame[BUFFER_SIZE] = {};

        if (!recvAll(clientSocket, (char*)&seq, sizeof(seq))) break;
        if (!recvAll(clientSocket, frame, BUFFER_SIZE)) break;

        cout << "Received Frame " << seq << ": " << frame << endl;

        if (seq < 0 || seq >= totalFrames) {
            cout << "Invalid frame!\n";
            continue;
        }

        if (seq == lossFrame && !lossDone) {
            cout << "Frame " << seq << " lost (simulated)!\n";
            lossDone = true;
            continue;
        }

        if (seq < base) {
            cout << "Duplicate frame received.\n";
        }
        else if (seq < base + WINDOW_SIZE) {
            if (!received[seq]) {
                received[seq] = true;
                count++;
                cout << "Frame " << seq << " accepted and buffered.\n";
            }
            else {
                cout << "Duplicate frame received.\n";
            }

            while (base < totalFrames && received[base]) {
                cout << "Delivering Frame " << base << " in order.\n";
                base++;
            }
        }
        else {
            cout << "Frame outside receiver window. Discarded.\n";
        }

        cout << "Sending ACK " << seq << "\n\n";

        if (!sendAll(clientSocket, (char*)&seq, sizeof(seq))) break;
    }

    cout << "All frames received successfully!\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
//g++ receiver.cpp -o receiver.exe -lws2_32
//g++ sender.cpp -o sender.exe -lws2_32 
//.\receiver.exe 2
//.\sender.exe
//tcp.port == 6002