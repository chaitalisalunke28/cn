
#include <iostream>
#include <fstream>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa;
    SOCKET serverSocket, clientSocket;
    sockaddr_in server, client;
    int clientSize = sizeof(client);

    WSAStartup(MAKEWORD(2, 2), &wsa);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 1);

    cout << "Waiting for client..." << endl;

    clientSocket = accept(serverSocket, (sockaddr*)&client, &clientSize);
    cout << "Client connected!" << endl;

    ofstream file("received.txt", ios::binary);

    char buffer[1024];
    int bytesReceived;

    while ((bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        file.write(buffer, bytesReceived);
    }

    file.close();

    cout << "File received successfully!" << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
