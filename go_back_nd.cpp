/*
#include <iostream>
#include <algorithm>
using namespace std;



//n	        Total number of frames
//windowSize	Maximum number of frames sender can send in one window
//lostFrame	Frame number to simulate as lost

int main() {
    int n, windowSize, lostFrame;

    cout << "===== GO-BACK-N ARQ PROTOCOL =====\n";

    cout << "Enter total number of frames: ";
    cin >> n;

    cout << "Enter sender window size: ";
    cin >> windowSize;

    if (n <= 0 || windowSize <= 0 || windowSize > n) {
        cout << "Invalid input!\n";
        return 0;
    }

    cout << "Enter frame number to lose (0 for no loss): ";
    cin >> lostFrame;

    if (lostFrame < 0 || lostFrame > n) {
        cout << "Invalid frame number!\n";
        return 0;
    }

    int base = 1;
    bool lossInjected = false;

    while (base <= n) {
        int endFrame = min(base + windowSize - 1, n);
        int expectedFrame = base;

        cout << "\n----------------------------------\n";
        cout << "Sender Window: Frames "
             << base << " to " << endFrame << endl;

        cout << "\nSender: Transmitting frames...\n";

        // Sender transmits all frames in the window
        for (int frame = base; frame <= endFrame; frame++) {
            cout << "Sender: Sending Frame " << frame << endl;

            if (frame == lostFrame && !lossInjected) {
                cout << "Network: Frame " << frame << " lost!\n";
                lossInjected = true;
                continue;
            }

            if (frame == expectedFrame) {
                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";

                expectedFrame++;
            } else {
                cout << "Receiver: Out-of-order Frame "
                     << frame << " discarded.\n";
            }
        }

        // Receiver sends cumulative acknowledgement
        cout << "\nReceiver: Sending ACK "
             << expectedFrame << endl;

        if (expectedFrame <= endFrame) {
            cout << "\nSender: Timeout occurred!\n";
            cout << "Sender: Go-Back-N retransmission starts "
                 << "from Frame " << expectedFrame << endl;

            // Retransmit all unacknowledged frames
            for (int frame = expectedFrame; frame <= endFrame; frame++) {
                cout << "\nSender: Retransmitting Frame "
                     << frame << endl;

                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";
            }

            cout << "\nReceiver: Sending cumulative ACK "
                 << endFrame + 1 << endl;

            base = endFrame + 1;
        } else {
            cout << "Sender: All frames in this window acknowledged.\n";
            base = endFrame + 1;
        }
    }

    cout << "\n==================================\n";
    cout << "All frames transmitted successfully!\n";

    return 0;
}


*/


#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>
#include <algorithm>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 6001
#define WINDOW_SIZE 4
#define BUFFER_SIZE 64

bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;

    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }

    return true;
}

bool recvAll(SOCKET s, char* data, int len) {
    int received = 0;

    while (received < len) {
        int n = recv(s, data + received, len - received, 0);
        if (n <= 0) return false;
        received += n;
    }

    return true;
}

void server(int lossFrame) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 1);

    cout << "Receiver waiting for connection...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    cout << "Sender connected!\n\n";

    int totalFrames;

    if (!recvAll(clientSocket, (char*)&totalFrames, sizeof(totalFrames))) {
        cout << "Failed to receive total frames.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    int expected = 0;
    bool lossDone = false;

    while (expected < totalFrames) {
        int seq;
        char frame[BUFFER_SIZE] = {};

        if (!recvAll(clientSocket, (char*)&seq, sizeof(seq))) break;

        if (!recvAll(clientSocket, frame, BUFFER_SIZE)) break;

        cout << "Received Frame " << seq << ": " << frame << endl;

        if (seq == lossFrame && !lossDone) {
            cout << "Frame " << seq << " lost (simulated)!\n";
            lossDone = true;
        }
        else if (seq == expected) {
            cout << "Frame " << seq << " accepted.\n";
            expected++;
        }
        else {
            cout << "Out-of-order frame discarded.\n";
        }

        cout << "Sending ACK " << expected << "\n\n";

        if (!sendAll(clientSocket, (char*)&expected, sizeof(expected))) break;
    }

    cout << "All frames received successfully!\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();
}

void client(const char* serverIP) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, serverIP, &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return;
    }

    cout << "Connected to receiver!\n";

    int totalFrames;

    cout << "Enter total number of frames: ";
    cin >> totalFrames;

    if (totalFrames <= 0) {
        cout << "Invalid number of frames.\n";
        closesocket(clientSocket);
        WSACleanup();
        return;
    }

    if (!sendAll(clientSocket, (char*)&totalFrames, sizeof(totalFrames))) {
        cout << "Failed to send frame count.\n";
        closesocket(clientSocket);
        WSACleanup();
        return;
    }

    int base = 0;

    while (base < totalFrames) {
        int nextSeq = min(base + WINDOW_SIZE, totalFrames);
        int batchCount = nextSeq - base;

        cout << "\nSending window:\n";

        for (int i = base; i < nextSeq; i++) {
            char frame[BUFFER_SIZE] = {};
            snprintf(frame, BUFFER_SIZE, "Frame_%d", i);

            cout << "Sending Frame " << i << endl;

            if (!sendAll(clientSocket, (char*)&i, sizeof(i)) ||
                !sendAll(clientSocket, frame, BUFFER_SIZE)) {
                cout << "Send failed!\n";
                closesocket(clientSocket);
                WSACleanup();
                return;
            }
        }

        int receivedACKs = 0;

        while (receivedACKs < batchCount) {
            fd_set readSet;
            FD_ZERO(&readSet);
            FD_SET(clientSocket, &readSet);

            timeval timeout{};
            timeout.tv_sec = 3;
            timeout.tv_usec = 0;

            int result = select(0, &readSet, NULL, NULL, &timeout);

            if (result == 0) {
                cout << "\nTimeout! Retransmitting outstanding frames.\n";
                break;
            }

            if (result == SOCKET_ERROR) {
                cout << "Select error!\n";
                closesocket(clientSocket);
                WSACleanup();
                return;
            }

            int ack;

            if (!recvAll(clientSocket, (char*)&ack, sizeof(ack))) {
                cout << "ACK receive failed!\n";
                closesocket(clientSocket);
                WSACleanup();
                return;
            }

            cout << "Received ACK " << ack << endl;

            if (ack > base && ack <= nextSeq) {
                base = ack;
            }

            receivedACKs++;
        }
    }

    cout << "\nAll frames transmitted successfully!\n";

    closesocket(clientSocket);
    WSACleanup();
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n";
        cout << "Receiver: gbn.exe server [lossFrame]\n";
        cout << "Sender:   gbn.exe client [serverIP]\n";
        return 0;
    }

    string mode = argv[1];

    if (mode == "server") {
        int lossFrame = -1;

        if (argc >= 3) {
            lossFrame = atoi(argv[2]);
        }

        server(lossFrame);
    }
    else if (mode == "client") {
        const char* serverIP = "127.0.0.1";

        if (argc >= 3) {
            serverIP = argv[2];
        }

        client(serverIP);
    }
    else {
        cout << "Invalid mode!\n";
    }

    return 0;
}
//g++ gbn.cpp -o gbn.exe -lws2_32
//.\gbn.exe server 2 one terminal
//.\gbn.exe client an   other terminal
