
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket;
    sockaddr_in server;

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    connect(clientSocket, (sockaddr*)&server, sizeof(server));

    int choice;
    string request;

    cout << "\n1. Arithmetic Calculator";
    cout << "\n2. Trigonometric Calculator";
    cout << "\nEnter choice: ";
    cin >> choice;

    if (choice == 1) {
        double a, b;
        char op;

        cout << "Enter first number: ";
        cin >> a;

        cout << "Enter operator (+, -, *, /): ";
        cin >> op;

        cout << "Enter second number: ";
        cin >> b;

        request = "A " + string(1, op) + " " +
                  to_string(a) + " " + to_string(b);
    }
    else if (choice == 2) {
        double angle;
        string op;

        cout << "\n1. sin";
        cout << "\n2. cos";
        cout << "\n3. tan";
        cout << "\nEnter operation: ";

        int trigChoice;
        cin >> trigChoice;

        if (trigChoice == 1)
            op = "sin";
        else if (trigChoice == 2)
            op = "cos";
        else if (trigChoice == 3)
            op = "tan";
        else {
            cout << "Invalid choice!";
            closesocket(clientSocket);
            WSACleanup();
            return 0;
        }

        cout << "Enter angle in degrees: ";
        cin >> angle;

        request = "T " + op + " " + to_string(angle);
    }
    else {
        cout << "Invalid choice!";
        closesocket(clientSocket);
        WSACleanup();
        return 0;
    }

    send(clientSocket, request.c_str(), (int)request.size(), 0);
    shutdown(clientSocket, SD_SEND);

    char buffer[1024] = {0};
    int bytes = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

    if (bytes > 0) {
        buffer[bytes] = '\0';
        cout << "\nServer Response: " << buffer << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
