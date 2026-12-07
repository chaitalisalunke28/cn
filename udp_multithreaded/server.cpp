//g++ -std=c++17 server.cpp -o server.exe -lws2_32 -pthread
//.\server.exe
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <mutex>
#include <string>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

SOCKET serverSocket;
atomic<bool> running(true);

sockaddr_in clientAddr{};
bool clientKnown = false;
mutex clientMutex;

void receiveMessages() {
    char buffer[1024];

    while (running) {
        sockaddr_in senderAddr{};
        int senderLen = sizeof(senderAddr);

        int bytes = recvfrom(
            serverSocket, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&senderAddr, &senderLen
        );

        if (bytes == SOCKET_ERROR) {
            if (!running) break;
            continue;
        }

        buffer[bytes] = '\0';

        {
            lock_guard<mutex> lock(clientMutex);
            clientAddr = senderAddr;
            clientKnown = true;
        }

        cout << "\nClient: " << buffer << "\nYou: " << flush;
    }
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    // Allow recvfrom() to check the running flag periodically.
    DWORD timeout = 500;
    setsockopt(serverSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP Server running on port 8080\n";
    cout << "Waiting for client messages...\n";

    thread receiver(receiveMessages);

    string message;

    while (running) {
        cout << "You: ";
        if (!getline(cin, message)) break;

        if (message == "/quit") break;

        lock_guard<mutex> lock(clientMutex);

        if (clientKnown) {
            sendto(serverSocket, message.c_str(),
                   (int)message.length(), 0,
                   (sockaddr*)&clientAddr, sizeof(clientAddr));
        } else {
            cout << "Waiting for the client to send its first message.\n";
        }
    }

    running = false;
    closesocket(serverSocket);
    receiver.join();
    WSACleanup();

    cout << "Server closed.\n";
    return 0;
}
