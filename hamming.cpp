
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Hamming(12,8) encoding with even parity
string encodeHamming(char ch) {
    vector<int> b(13, 0);

    // Convert ASCII character into 8 bits
    for (int i = 0; i < 8; i++) {
        int bit = (ch >> (7 - i)) & 1;
        int pos[] = {3, 5, 6, 7, 9, 10, 11, 12};
        b[pos[i]] = bit;
    }

    // Calculate parity bits
    int parityPos[] = {1, 2, 4, 8};

    for (int p : parityPos) {
        int parity = 0;
        for (int i = 1; i <= 12; i++) {
            if ((i & p) && i != p)
                parity ^= b[i];
        }
        b[p] = parity;
    }

    string code = "";
    for (int i = 1; i <= 12; i++)
        code += char('0' + b[i]);

    return code;
}

// Decode and correct a received Hamming code
void decodeHamming(string code) {
    vector<int> b(13, 0);

    for (int i = 1; i <= 12; i++)
        b[i] = code[i - 1] - '0';

    int syndrome = 0;
    int parityPos[] = {1, 2, 4, 8};

    for (int p : parityPos) {
        int parity = 0;
        for (int i = 1; i <= 12; i++) {
            if (i & p)
                parity ^= b[i];
        }
        if (parity)
            syndrome += p;
    }

    cout << "\nReceived code: " << code;
    cout << "\nSyndrome: " << syndrome;

    if (syndrome >= 1 && syndrome <= 12) {
        cout << "\nError detected at bit position: " << syndrome;
        b[syndrome] ^= 1;
        cout << "\nSingle-bit error corrected.";
    } else if (syndrome == 0) {
        cout << "\nNo error detected.";
    } else {
        cout << "\nInvalid syndrome. Cannot correct.";
        return;
    }

    string corrected = "";
    for (int i = 1; i <= 12; i++)
        corrected += char('0' + b[i]);

    cout << "\nCorrected code: " << corrected;

    int dataPos[] = {3, 5, 6, 7, 9, 10, 11, 12};
    unsigned char value = 0;

    for (int pos : dataPos)
        value = (value << 1) | b[pos];

    cout << "\nDecoded ASCII character: " << value;
    cout << "\nASCII value: " << (int)value << endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: hamming.exe server OR hamming.exe client";
        return 0;
    }

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.";
        return 1;
    }

    string mode = argv[1];

    if (mode == "server") {
        SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(5000);
        serverAddr.sin_addr.s_addr = INADDR_ANY;

        if (bind(serverSock, (sockaddr*)&serverAddr,
                 sizeof(serverAddr)) == SOCKET_ERROR) {
            cout << "Bind failed.";
            closesocket(serverSock);
            WSACleanup();
            return 1;
        }

        listen(serverSock, 1);
        cout << "Receiver waiting on port 5000...\n";

        SOCKET clientSock = accept(serverSock, NULL, NULL);
        if (clientSock == INVALID_SOCKET) {
            cout << "Accept failed.";
            closesocket(serverSock);
            WSACleanup();
            return 1;
        }

        char buffer[13] = {0};
        int total = 0;

        while (total < 12) {
            int n = recv(clientSock, buffer + total, 12 - total, 0);
            if (n <= 0) break;
            total += n;
        }

        if (total == 12) {
            decodeHamming(string(buffer, 12));
        } else {
            cout << "Incomplete data received.";
        }

        closesocket(clientSock);
        closesocket(serverSock);
    }
    else if (mode == "client") {
        char ch;
        cout << "Enter an ASCII character: ";
        cin >> ch;

        string code = encodeHamming(ch);
        cout << "Original Hamming code: " << code << endl;

        int errorPos;
        cout << "Enter error position (0 for no error, 1-12 to introduce error): ";
        cin >> errorPos;

        if (errorPos >= 1 && errorPos <= 12) {
            code[errorPos - 1] =
                (code[errorPos - 1] == '0') ? '1' : '0';
        }

        cout << "Code being transmitted: " << code << endl;

        SOCKET clientSock = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(5000);
        inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

        if (connect(clientSock, (sockaddr*)&serverAddr,
                    sizeof(serverAddr)) == SOCKET_ERROR) {
            cout << "Connection failed. Start the receiver first.";
            closesocket(clientSock);
            WSACleanup();
            return 1;
        }

        send(clientSock, code.c_str(), 12, 0);
        cout << "Data sent successfully.\n";

        closesocket(clientSock);
    }
    else {
        cout << "Invalid mode. Use server or client.";
    }

    WSACleanup();
    return 0;
}












// g++ hamming.cpp -o hamming.exe -lws2_32
// hamming.exe server 
// hamming.exe client