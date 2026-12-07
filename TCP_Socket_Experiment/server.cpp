
#include <iostream>
#include <winsock2.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main()
{
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in server, client;
    int clientSize = sizeof(client);
    char buffer[1024] = {0};

    // Initialize Winsock
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bind(serverSocket, (sockaddr*)&server, sizeof(server));

    // Listen for connections
    listen(serverSocket, 3);

    cout << "Server waiting for client..." << endl;

    // Accept client
    clientSocket = accept(serverSocket,
                         (sockaddr*)&client, &clientSize);

    cout << "Client connected!" << endl;

    // Receive message
    recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    cout << "Client says: " << buffer << endl;

    // Send reply
    string msg = "Hello Client!";
    send(clientSocket, msg.c_str(), (int)msg.size(), 0);

    cout << "Reply sent!" << endl;

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
