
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
            cout << "\nServer disconnected!\n";
            running = false;
            break;
        }

        buffer[bytes] = '\0';
        cout << "\nServer: " << buffer << endl;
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

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    string serverIP;

    cout << "Enter server IP address: ";
    cin >> serverIP;
    cin.ignore();

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);

    if (inet_pton(AF_INET, serverIP.c_str(),
                  &serverAddress.sin_addr) != 1) {
        cout << "Invalid IP address!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server!\n";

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
    WSACleanup();

    cout << "Client closed.\n";
    return 0;
}
