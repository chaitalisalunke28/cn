//g++ -std=c++17 client.cpp -o client.exe -lws2_32 -pthread
//.\client.exe
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <string>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

SOCKET clientSocket;
atomic<bool> running(true);

sockaddr_in serverAddr{};

void receiveMessages() {
    char buffer[1024];

    while (running) {
        sockaddr_in senderAddr{};
        int senderLen = sizeof(senderAddr);

        int bytes = recvfrom(
            clientSocket, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&senderAddr, &senderLen
        );

        if (bytes == SOCKET_ERROR) {
            if (!running) break;
            continue;
        }

        buffer[bytes] = '\0';
        cout << "\nServer: " << buffer << "\nYou: " << flush;
    }
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed\n";
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    DWORD timeout = 500;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    string serverIP;
    cout << "Enter server IP address: ";
    cin >> serverIP;
    cin.ignore();

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    if (inet_pton(AF_INET, serverIP.c_str(),
                  &serverAddr.sin_addr) != 1) {
        cout << "Invalid IP address\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP Client started!\n";

    thread receiver(receiveMessages);

    string message;

    while (running) {
        cout << "You: ";
        if (!getline(cin, message)) break;

        if (message == "/quit") break;

        int sent = sendto(
            clientSocket, message.c_str(),
            (int)message.length(), 0,
            (sockaddr*)&serverAddr, sizeof(serverAddr)
        );

        if (sent == SOCKET_ERROR) {
            cout << "Message sending failed\n";
        }
    }

    running = false;
    closesocket(clientSocket);
    receiver.join();
    WSACleanup();

    cout << "Client closed.\n";
    return 0;
}
