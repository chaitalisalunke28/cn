/*
#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

int main() {
    int n, windowSize, lostFrame;

    cout << "===== SELECTIVE REPEAT ARQ =====\n";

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

    // Track acknowledged and received frames
    vector<bool> acked(n + 1, false);
    vector<bool> received(n + 1, false);

    int base = 1;
    int expectedFrame = 1;

    bool lossInjected = false;

    while (base <= n) {

        int endFrame = min(base + windowSize - 1, n);

        cout << "\n----------------------------------\n";
        cout << "Sender Window: Frames "
             << base << " to " << endFrame << endl;

        cout << "\nSender: Transmitting frames...\n";

        // Send all frames in the current window
        for (int frame = base; frame <= endFrame; frame++) {

            cout << "\nSender: Sending Frame "
                 << frame << endl;

            // Simulate one frame loss
            if (frame == lostFrame && !lossInjected) {
                cout << "Network: Frame " << frame
                     << " lost!\n";

                lossInjected = true;
                continue;
            }

            // Receiver receives and buffers the frame
            received[frame] = true;

            if (frame == expectedFrame) {
                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";
            }
            else {
                cout << "Receiver: Frame " << frame
                     << " received out of order.\n";

                cout << "Receiver: Buffering Frame "
                     << frame << endl;
            }

            // Individual acknowledgement
            cout << "Receiver: Sending ACK "
                 << frame << endl;

            acked[frame] = true;

            // Move expected frame when missing frames arrive
            while (expectedFrame <= n &&
                   received[expectedFrame]) {
                expectedFrame++;
            }
        }

        // Retransmit only unacknowledged frames
        cout << "\nChecking acknowledgements...\n";

        for (int frame = base; frame <= endFrame; frame++) {

            if (!acked[frame]) {

                cout << "\nSender: ACK not received for Frame "
                     << frame << endl;

                cout << "Sender: Timeout! Retransmitting Frame "
                     << frame << endl;

                // Retransmission
                received[frame] = true;

                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";

                cout << "Receiver: Sending ACK "
                     << frame << endl;

                acked[frame] = true;

                // Deliver buffered frames in order
                while (expectedFrame <= n &&
                       received[expectedFrame]) {
                    expectedFrame++;
                }
            }
        }

        cout << "\nSender: All frames in this window "
             << "acknowledged.\n";

        // Slide the sender window
        base = endFrame + 1;
    }

    cout << "\n==================================\n";
    cout << "All frames transmitted successfully!\n";

    return 0;
}



*/

//g++ sr.cpp -o sr.exe -lws2_32
//.\sr.exe server 2
//.\sr.exe client


#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <vector>
#include <cstring>
#include <algorithm>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

#define PORT 6002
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

// RECEIVER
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
        cout << "Failed to receive frame count.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return;
    }

    vector<bool> received(totalFrames, false);

    int base = 0;
    int count = 0;
    bool lossDone = false;

    while (count < totalFrames) {
        int seq;
        char frame[BUFFER_SIZE] = {};

        if (!recvAll(clientSocket, (char*)&seq, sizeof(seq))) break;
        if (!recvAll(clientSocket, frame, BUFFER_SIZE)) break;

        cout << "Received Frame " << seq << ": " << frame << endl;

        if (seq < 0 || seq >= totalFrames) {
            cout << "Invalid frame!\n";
            continue;
        }

        if (seq == lossFrame && !lossDone) {
            cout << "Frame " << seq << " lost (simulated)!\n";
            lossDone = true;
            continue;
        }

        if (seq < base) {
            cout << "Duplicate frame received.\n";
        }
        else if (seq < base + WINDOW_SIZE) {
            if (!received[seq]) {
                received[seq] = true;
                count++;
                cout << "Frame " << seq << " accepted and buffered.\n";
            }
            else {
                cout << "Duplicate frame received.\n";
            }

            while (base < totalFrames && received[base]) {
                cout << "Delivering Frame " << base << " in order.\n";
                base++;
            }
        }
        else {
            cout << "Frame outside receiver window. Discarded.\n";
        }

        cout << "Sending ACK " << seq << "\n\n";

        if (!sendAll(clientSocket, (char*)&seq, sizeof(seq))) break;
    }

    cout << "All frames received successfully!\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();
}

// SENDER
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

    vector<bool> acked(totalFrames, false);

    int base = 0;

    while (base < totalFrames) {
        int end = min(base + WINDOW_SIZE, totalFrames);

        while (true) {
            cout << "\nSending unacknowledged frames:\n";

            for (int i = base; i < end; i++) {
                if (!acked[i]) {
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
            }

            int outstanding = 0;
            for (int i = base; i < end; i++) {
                if (!acked[i]) outstanding++;
            }

            while (outstanding > 0) {
                fd_set readSet;
                FD_ZERO(&readSet);
                FD_SET(clientSocket, &readSet);

                timeval timeout{};
                timeout.tv_sec = 3;
                timeout.tv_usec = 0;

                int result = select(0, &readSet, NULL, NULL, &timeout);

                if (result == 0) {
                    cout << "\nTimeout! Retransmitting only unacknowledged frames.\n";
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

                if (ack >= base && ack < end && !acked[ack]) {
                    acked[ack] = true;
                    outstanding--;
                }
            }

            if (outstanding == 0) {
                break;
            }
        }

        while (base < totalFrames && acked[base]) {
            base++;
        }
    }

    cout << "\nAll frames transmitted successfully!\n";

    closesocket(clientSocket);
    WSACleanup();
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n";
        cout << "Receiver: sr.exe server [lossFrame]\n";
        cout << "Sender:   sr.exe client [serverIP]\n";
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
