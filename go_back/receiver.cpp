
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 6001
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

    int expected = 0;
    bool lossDone = false;

    while (expected < totalFrames) {
        int seq;
        char frame[BUFFER_SIZE] = {};

        if (!recvAll(clientSocket, (char*)&seq, sizeof(seq))) break;

        if (!recvAll(clientSocket, frame, BUFFER_SIZE)) break;

        cout << "Received Frame " << seq << ": " << frame << endl;

        if (seq == lossFrame && !lossDone) {
            cout << "Frame " << seq << " lost (simulated)!\n";
            lossDone = true;
        }
        else if (seq == expected) {
            cout << "Frame " << seq << " accepted.\n";
            expected++;
        }
        else {
            cout << "Out-of-order frame discarded.\n";
        }

        cout << "Sending ACK " << expected << "\n\n";

        if (!sendAll(clientSocket, (char*)&expected, sizeof(expected))) {
            break;
        }
    }

    cout << "All frames received successfully!\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
