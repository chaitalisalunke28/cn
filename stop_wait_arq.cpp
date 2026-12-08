/*
#include <iostream>
using namespace std;

int main() {
    int n, lossFrame, lossType; 

//n	         Total number of frames
//lossFrame	Frame number where loss occurs
//lossType	Type of transmission condition


    cout << "STOP AND WAIT ARQ (ONE BIT ARQ)\n";

    cout << "Enter number of frames: ";
    cin >> n;

    cout << "\nSelect transmission condition:\n";
    cout << "0. No loss\n";
    cout << "1. Frame loss\n";
    cout << "2. ACK loss\n";
    cout << "Enter choice: ";
    cin >> lossType;

    if (n <= 0 || lossType < 0 || lossType > 2) {
        cout << "Invalid input!\n";
        return 0;
    }

    lossFrame = 0;

    if (lossType != 0) {
        cout << "Enter frame number where loss occurs (1 to "
             << n << "): ";
        cin >> lossFrame;

        if (lossFrame < 1 || lossFrame > n) {
            cout << "Invalid frame number!\n";
            return 0;
        }
    }

    int expectedSeq = 0;

    for (int i = 1; i <= n; i++) {
        int seq = (i - 1) % 2;
        bool delivered = false;
        int attempt = 0;

        cout << "\n================================\n";
        cout << "Sending Frame " << i
             << " with Sequence Number " << seq << endl;

        while (!delivered) {
            attempt++;

            cout << "\nAttempt " << attempt << ":\n";
            cout << "Sender: Transmitting Frame "
                 << i << " (Seq " << seq << ")\n";

            // Simulate frame loss on first attempt
            if (i == lossFrame && lossType == 1
                && attempt == 1) {
                cout << "Network: Frame lost!\n";
                cout << "Sender: Timeout! Retransmitting...\n";
                continue;
            }

            // Receiver checks the sequence number
            if (seq == expectedSeq) {
                cout << "Receiver: Frame received successfully.\n";
                cout << "Receiver: Accepting data.\n";

                expectedSeq = 1 - expectedSeq;
            } else {
                cout << "Receiver: Duplicate frame detected.\n";
                cout << "Receiver: Discarding duplicate data.\n";
            }

            int ack = expectedSeq;

            cout << "Receiver: Sending ACK " << ack << endl;

            // Simulate ACK loss on first attempt
            if (i == lossFrame && lossType == 2
                && attempt == 1) {
                cout << "Network: ACK lost!\n";
                cout << "Sender: Timeout! Retransmitting...\n";
                continue;
            }

            cout << "Sender: ACK " << ack
                 << " received.\n";
            cout << "Sender: Frame " << i
                 << " transmitted successfully.\n";

            delivered = true;
        }
    }

    cout << "\n================================\n";
    cout << "All frames transmitted successfully!\n";

    return 0;
}

*/
// g++ stop_wait_arq.cpp -o stop_wait_arq.exe -lws2_32
//.\stop_wait_arq.exe server
//.\stop_wait_arq.exe client

#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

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

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage: stop_wait.exe server OR client\n";
        return 0;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string mode = argv[1];

    if (mode == "server") {
        SOCKET server = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(6000);
        addr.sin_addr.s_addr = INADDR_ANY;

        bind(server, (sockaddr*)&addr, sizeof(addr));
        listen(server, 1);

        cout << "Receiver waiting...\n";

        SOCKET client = accept(server, NULL, NULL);

        int expected = 0;
        int totalFrames = 0;
        recvAll(client, (char*)&totalFrames, sizeof(totalFrames));

        while (totalFrames > 0) {
            int seq;
            int frame;

            if (!recvAll(client, (char*)&seq, sizeof(seq)) ||
                !recvAll(client, (char*)&frame, sizeof(frame)))
                break;

            cout << "\nReceived Frame " << seq
                 << " : " << frame;

            char ack = 'N';

            if (seq == expected) {
                cout << " -> Accepted";
                ack = 'A';
                expected = 1 - expected;
                totalFrames--;
            } else {
                cout << " -> Duplicate discarded";
                ack = 'A';
            }

            sendAll(client, &ack, 1);
        }

        cout << "\nAll frames received.\n";

        closesocket(client);
        closesocket(server);
    }

    else if (mode == "client") {
        SOCKET client = socket(AF_INET, SOCK_STREAM, 0);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(6000);
        inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

        if (connect(client, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            cout << "Connection failed.\n";
            closesocket(client);
            WSACleanup();
            return 1;
        }

        int n;
        cout << "Enter number of frames: ";
        cin >> n;

        sendAll(client, (char*)&n, sizeof(n));

        int seq = 0;

        for (int i = 0; i < n; i++) {
            int frame = i + 1;
            bool acknowledged = false;

            while (!acknowledged) {
                cout << "\nSending Frame " << seq
                     << " : " << frame;

                sendAll(client, (char*)&seq, sizeof(seq));
                sendAll(client, (char*)&frame, sizeof(frame));

                // Wait maximum 3 seconds for ACK
                fd_set readSet;
                FD_ZERO(&readSet);
                FD_SET(client, &readSet);

                timeval timeout{};
                timeout.tv_sec = 3;

                int ready = select(0, &readSet, NULL, NULL, &timeout);

                if (ready > 0) {
                    char ack;

                    if (!recvAll(client, &ack, 1))
                        break;

                    if (ack == 'A') {
                        cout << "\nACK received for Frame " << seq;
                        acknowledged = true;
                    }
                } else {
                    cout << "\nTimeout! Retransmitting Frame "
                         << seq;
                }
            }

            if (!acknowledged) break;

            seq = 1 - seq;
        }

        cout << "\nTransmission completed.\n";
        closesocket(client);
    }

    WSACleanup();
    return 0;
}

