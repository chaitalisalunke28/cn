
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const string GENERATOR = "1101";

// Calculate CRC remainder using modulo-2 division
string getRemainder(string data) {
    string temp = data;

    for (int i = 0; i <= (int)temp.size() - 4; i++) {
        if (temp[i] == '1') {
            for (int j = 0; j < 4; j++) {
                temp[i + j] =
                    (temp[i + j] == GENERATOR[j]) ? '0' : '1';
            }
        }
    }

    return temp.substr(temp.size() - 3);
}

// Convert character into 8-bit binary
string toBinary(char ch) {
    string bits = "";

    for (int i = 7; i >= 0; i--)
        bits += ((ch >> i) & 1) ? '1' : '0';

    return bits;
}

// Generate data + CRC frame
string encodeCRC(char ch) {
    string data = toBinary(ch);
    string padded = data + "000";
    string crc = getRemainder(padded);

    return data + crc;
}

// Check whether received frame has an error
bool checkCRC(string frame) {
    return getRemainder(frame) == "000";
}

// Receive exactly n bytes
bool receiveExact(SOCKET sock, char* buffer, int n) {
    int received = 0;

    while (received < n) {
        int r = recv(sock, buffer + received, n - received, 0);
        if (r <= 0) return false;
        received += r;
    }

    return true;
}

// Send exactly n bytes
bool sendExact(SOCKET sock, const char* buffer, int n) {
    int sent = 0;

    while (sent < n) {
        int s = send(sock, buffer + sent, n - sent, 0);
        if (s <= 0) return false;
        sent += s;
    }

    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: crc.exe server OR crc.exe client";
        return 0;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string mode = argv[1];

    if (mode == "server") {
        SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(5001);
        serverAddr.sin_addr.s_addr = INADDR_ANY;

        if (bind(serverSock, (sockaddr*)&serverAddr,
                 sizeof(serverAddr)) == SOCKET_ERROR) {
            cout << "Bind failed.";
            closesocket(serverSock);
            WSACleanup();
            return 1;
        }

        listen(serverSock, 1);
        cout << "Receiver waiting on port 5001...\n";

        SOCKET clientSock = accept(serverSock, NULL, NULL);

        if (clientSock == INVALID_SOCKET) {
            cout << "Connection failed.";
            closesocket(serverSock);
            WSACleanup();
            return 1;
        }

        for (int attempt = 1; attempt <= 2; attempt++) {
            char buffer[11];

            if (!receiveExact(clientSock, buffer, 11)) {
                cout << "Receive failed.";
                break;
            }

            string frame(buffer, 11);

            cout << "\nReceived frame: " << frame;
            cout << "\nCRC remainder: " << getRemainder(frame);

            if (checkCRC(frame)) {
                cout << "\nNo error detected. Sending ACK.";

                char response = 'A';
                sendExact(clientSock, &response, 1);

                unsigned char value = 0;
                for (int i = 0; i < 8; i++)
                    value = (value << 1) | (frame[i] - '0');

                cout << "\nDecoded character: " << value;
                cout << "\nASCII value: " << (int)value << endl;
                break;
            } else {
                cout << "\nError detected. Sending NAK.";

                char response = 'N';
                sendExact(clientSock, &response, 1);

                if (attempt == 2)
                    cout << "\nRetransmission also failed.\n";
            }
        }

        closesocket(clientSock);
        closesocket(serverSock);
    }

    else if (mode == "client") {
        char ch;
        cout << "Enter an ASCII character: ";
        cin >> ch;

        string originalFrame = encodeCRC(ch);
        string transmittedFrame = originalFrame;

        cout << "Original CRC frame: " << originalFrame;

        int errorPos;
        cout << "\nEnter error position (0 for no error, 1-11 to introduce error): ";
        cin >> errorPos;

        if (errorPos >= 1 && errorPos <= 11) {
            transmittedFrame[errorPos - 1] =
                (transmittedFrame[errorPos - 1] == '0') ? '1' : '0';
        }

        SOCKET clientSock = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(5001);
        inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

        if (connect(clientSock, (sockaddr*)&serverAddr,
                    sizeof(serverAddr)) == SOCKET_ERROR) {
            cout << "\nConnection failed. Start the receiver first.";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        cout << "\nSending frame: " << transmittedFrame;
        sendExact(clientSock, transmittedFrame.c_str(), 11);

        char response;
        if (receiveExact(clientSock, &response, 1)) {
            if (response == 'N') {
                cout << "\nNAK received. Retransmitting original frame...";
                sendExact(clientSock, originalFrame.c_str(), 11);

                if (receiveExact(clientSock, &response, 1)) {
                    if (response == 'A')
                        cout << "\nACK received. Retransmission successful.";
                    else
                        cout << "\nRetransmission unsuccessful.";
                }
            } else if (response == 'A') {
                cout << "\nACK received. Data transmitted successfully.";
            }
        }

        closesocket(clientSock);
    }

    else {
        cout << "Invalid mode. Use server or client.";
    }

    WSACleanup();
    return 0;
}
