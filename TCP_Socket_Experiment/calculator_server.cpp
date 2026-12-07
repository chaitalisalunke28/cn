
#include <iostream>
#include <winsock2.h>
#include <cmath>
#include <sstream>
#include <string>
using namespace std;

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

    cout << "Calculator Server Waiting..." << endl;

    clientSocket = accept(serverSocket, (sockaddr*)&client, &clientSize);
    cout << "Client Connected!" << endl;

    char buffer[1024] = {0};
    string request;

    int bytes;
    while ((bytes = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        request.append(buffer, bytes);
    }

    stringstream ss(request);
    char type;
    string operation;
    double a, b, result = 0;

    ss >> type >> operation;

    string response;

    if (type == 'A') {
        ss >> a >> b;

        if (operation == "+")
            result = a + b;
        else if (operation == "-")
            result = a - b;
        else if (operation == "*")
            result = a * b;
        else if (operation == "/") {
            if (b == 0) {
                response = "Error: Division by zero!";
            } else {
                result = a / b;
            }
        } else {
            response = "Invalid arithmetic operation!";
        }

        if (response.empty())
            response = "Result = " + to_string(result);
    }
    else if (type == 'T') {
        ss >> a;

        const double PI = acos(-1.0);
        double angle = a * PI / 180.0;

        if (operation == "sin")
            result = sin(angle);
        else if (operation == "cos")
            result = cos(angle);
        else if (operation == "tan") {
            if (fabs(cos(angle)) < 1e-12) {
                response = "Error: Tangent is undefined!";
            } else {
                result = tan(angle);
            }
        } else {
            response = "Invalid trigonometric operation!";
        }

        if (response.empty())
            response = "Result = " + to_string(result);
    }
    else {
        response = "Invalid calculator type!";
    }

    send(clientSocket, response.c_str(), (int)response.size(), 0);

    cout << "Request: " << request << endl;
    cout << "Response: " << response << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
