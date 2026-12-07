
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

bool sendAll(SOCKET s, const char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = send(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket;
    sockaddr_in server;

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    int choice;
    string filename;
    char type;

    cout << "\n1. Audio File Transfer";
    cout << "\n2. Video File Transfer";
    cout << "\nEnter choice: ";
    cin >> choice;

    if (choice == 1) {
        filename = "audio.mp3";
        type = 'A';
    }
    else if (choice == 2) {
        filename = "video.mp4";
        type = 'V';
    }
    else {
        cout << "Invalid choice!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    ifstream file(filename, ios::binary);

    if (!file) {
        cout << "File not found: " << filename << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send file type to server
    if (!sendAll(clientSocket, &type, 1)) {
        cout << "Failed to send file type!" << endl;
        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char buffer[4096];
    bool success = true;

    while (file.read(buffer, sizeof(buffer)) ||
           file.gcount() > 0) {
        if (!sendAll(clientSocket, buffer,
                     (int)file.gcount())) {
            success = false;
            break;
        }
    }

    file.close();
    shutdown(clientSocket, SD_SEND);

    if (success)
        cout << "File sent successfully: " << filename << endl;
    else
        cout << "File transfer failed!" << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
