
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main()
{
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server;
    char buffer[1024] = {0};

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    // Connect to server
    connect(clientSocket, (sockaddr*)&server, sizeof(server));

    cout << "Connected to server!" << endl;

    // Send message
    string msg = "Hello Server!";
    send(clientSocket, msg.c_str(), (int)msg.size(), 0);

    cout << "Message sent!" << endl;

    // Receive reply
    recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    cout << "Server says: " << buffer << endl;

    // Close socket
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
