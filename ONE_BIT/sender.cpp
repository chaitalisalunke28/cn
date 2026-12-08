
#include <iostream>
#include <winsock2.h>
#include <string>

using namespace std;

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Set ACK timeout to 3 seconds
    DWORD timeout = 3000;

    setsockopt(
        clientSocket, SOL_SOCKET, SO_RCVTIMEO,
        (const char*)&timeout, sizeof(timeout)
    );

    int seq = 0;
    string message;
    char buffer[1024];

    cout << "One Bit ARQ Sender Started...\n";

    while (true) {
        cout << "\nEnter message (exit to stop): ";
        getline(cin, message);

        if (message == "exit")
            break;

        if (message.empty()) {
            cout << "Empty message not allowed.\n";
            continue;
        }

        string frame = to_string(seq) + "|" + message;
        bool acknowledged = false;

        while (!acknowledged) {

            // Send frame
            int sent = sendto(
                clientSocket, frame.c_str(),
                (int)frame.length(), 0,
                (sockaddr*)&serverAddr, sizeof(serverAddr)
            );

            if (sent == SOCKET_ERROR) {
                cout << "Frame sending failed\n";
                break;
            }

            cout << "Sent Frame: " << frame << endl;

            sockaddr_in fromAddr{};
            int fromLen = sizeof(fromAddr);

            // Wait for ACK
            int bytes = recvfrom(
                clientSocket, buffer, sizeof(buffer) - 1, 0,
                (sockaddr*)&fromAddr, &fromLen
            );

            if (bytes == SOCKET_ERROR) {
                cout << "ACK timeout! Retransmitting frame...\n";
                continue;
            }

            buffer[bytes] = '\0';
            string ack(buffer);

            // Verify expected ACK
            if (ack == "ACK|" + to_string(1 - seq)) {
                cout << "Received " << ack << endl;
                cout << "Frame transmitted successfully!\n";

                acknowledged = true;
                seq = 1 - seq;
            }
            else {
                cout << "Incorrect ACK received. Waiting again...\n";
            }
        }

        if (!acknowledged) {
            cout << "Transmission stopped due to send failure.\n";
            break;
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "\nSender closed.\n";

    return 0;
}
