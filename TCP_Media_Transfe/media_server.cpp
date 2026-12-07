
#include <iostream>
#include <fstream>
#include <winsock2.h>
using namespace std;

bool receiveAll(SOCKET s, char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = recv(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket, clientSocket;
    sockaddr_in server, client;
    int clientSize = sizeof(client);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 1);

    cout << "Media Server Waiting..." << endl;

    clientSocket = accept(serverSocket, (sockaddr*)&client, &clientSize);
    cout << "Client Connected!" << endl;

    char type;
    if (!receiveAll(clientSocket, &type, 1)) {
        cout << "Could not receive file type!" << endl;
    } else {
        string filename;

        if (type == 'A')
            filename = "received_audio.mp3";
        else if (type == 'V')
            filename = "received_video.mp4";
        else {
            filename = "";
            cout << "Invalid file type!" << endl;
        }

        if (!filename.empty()) {
            ofstream file(filename, ios::binary);

            if (!file) {
                cout << "Cannot create output file!" << endl;
            } else {
                char buffer[4096];
                int bytes;

                while ((bytes = recv(clientSocket, buffer,
                                     sizeof(buffer), 0)) > 0) {
                    file.write(buffer, bytes);
                }

                file.close();

                if (bytes == 0)
                    cout << "File received successfully: "
                         << filename << endl;
                else
                    cout << "File transfer interrupted!" << endl;
            }
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
