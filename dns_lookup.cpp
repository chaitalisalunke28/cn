
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int choice;
    cout << "1. Domain to IP (Forward Lookup)\n";
    cout << "2. IP to Domain (Reverse Lookup)\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 1) {
        string domain;
        cout << "Enter domain name: ";
        cin >> domain;

        addrinfo hints{}, *result;
        hints.ai_family = AF_INET;

        if (getaddrinfo(domain.c_str(), NULL, &hints, &result) == 0) {
            char ip[INET_ADDRSTRLEN];
            auto addr = (sockaddr_in*)result->ai_addr;
            inet_ntop(AF_INET, &addr->sin_addr, ip, sizeof(ip));
            cout << "IP Address: " << ip << endl;
            freeaddrinfo(result);
        } else {
            cout << "DNS lookup failed\n";
        }
    }
    else if (choice == 2) {
        string ip;
        cout << "Enter IP address: ";
        cin >> ip;

        sockaddr_in addr{};
        addr.sin_family = AF_INET;

        if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) == 1) {
            char host[NI_MAXHOST];

            if (getnameinfo((sockaddr*)&addr, sizeof(addr),
                            host, sizeof(host), NULL, 0,
                            NI_NAMEREQD) == 0) {
                cout << "Domain Name: " << host << endl;
            } else {
                cout << "Reverse DNS record not found\n";
            }
        } else {
            cout << "Invalid IP address\n";
        }
    }

    WSACleanup();
    return 0;
}
