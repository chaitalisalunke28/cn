
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <thread>
#include <atomic>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

atomic<bool> running(true);

// Thread for receiving messages
void receiveMessages(SOCKET clientSocket) {
    char buffer[1024];

    while (running) {
        int bytes = recv(clientSocket, buffer,
                         sizeof(buffer) - 1, 0);

        if (bytes <= 0) {
            cout << "\nClient disconnected!\n";
            running = false;
            break;
        }

        buffer[bytes] = '\0';
        cout << "\nClient: " << buffer << endl;
        cout << "You: ";
        cout.flush();
    }
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 1) == SOCKET_ERROR) {
        cout << "Listen failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server waiting for client...\n";

    SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected!\n";

    // Start receiving thread
    thread receiver(receiveMessages, clientSocket);

    string message;

    while (running) {
        cout << "You: ";
        if (!getline(cin, message))
            break;

        if (message == "/quit")
            break;

        message += "\n";

        if (send(clientSocket, message.c_str(),
                 (int)message.length(), 0) == SOCKET_ERROR) {
            cout << "Send failed!\n";
            break;
        }
    }

    running = false;
    shutdown(clientSocket, SD_BOTH);

    receiver.join();

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    cout << "Server closed.\n";
    return 0;
}
