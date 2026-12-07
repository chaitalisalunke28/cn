
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    connect(clientSocket, (sockaddr*)&server, sizeof(server));

    ifstream file("sample.txt", ios::binary);

    if (!file) {
        cout << "File not found!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char buffer[1024];

    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
        send(clientSocket, buffer, (int)file.gcount(), 0);
    }

    cout << "File sent successfully!" << endl;

    file.close();
    shutdown(clientSocket, SD_SEND);
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
