
#include <iostream>
#include <winsock2.h>
#include <string>
#include <cstdio>

using namespace std;

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Allow address reuse
    BOOL reuse = TRUE;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               (char*)&reuse, sizeof(reuse));

    sockaddr_in serverAddr{}, clientAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed: " << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "One Bit ARQ Receiver Started...\n";
    cout << "Waiting for frames...\n";

    int expectedSeq = 0;
    char buffer[1024];

    while (true) {
        int clientLen = sizeof(clientAddr);

        int bytes = recvfrom(
            serverSocket, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&clientAddr, &clientLen
        );

        if (bytes == SOCKET_ERROR)
            continue;

        buffer[bytes] = '\0';

        int seq;
        char message[1000];

        if (sscanf(buffer, "%d|%999[^\n]", &seq, message) != 2)
            continue;

        if (seq != 0 && seq != 1)
            continue;

        cout << "\nReceived Frame: " << message;
        cout << " | Sequence Number: " << seq << endl;

        if (seq == expectedSeq) {
            cout << "Frame accepted\n";
            expectedSeq = 1 - expectedSeq;
        }
        else {
            cout << "Duplicate frame discarded\n";
        }

        // ACK contains the next expected sequence number
        string ack = "ACK|" + to_string(expectedSeq);

        int sent = sendto(
            serverSocket, ack.c_str(), (int)ack.length(), 0,
            (sockaddr*)&clientAddr, clientLen
        );

        if (sent == SOCKET_ERROR)
            cout << "ACK sending failed\n";
        else
            cout << "Sent " << ack << endl;
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
