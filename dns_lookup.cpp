
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstring>
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int choice;
    cout << "\n===== DNS LOOKUP =====\n";
    cout << "1. Domain Name to IP Address\n";
    cout << "2. IP Address to Domain Name\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 1) {
        char hostname[256];

        cout << "Enter domain name: ";
        cin >> hostname;

        struct addrinfo hints = {}, *result;

        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        int status = getaddrinfo(hostname, NULL, &hints, &result);

        if (status == 0) {
            char ip[INET_ADDRSTRLEN];

            for (struct addrinfo *p = result; p != NULL; p = p->ai_next) {
                struct sockaddr_in *addr =
                    (struct sockaddr_in *)p->ai_addr;

                inet_ntop(AF_INET, &addr->sin_addr, ip, sizeof(ip));

                cout << "IP Address: " << ip << endl;
            }

            freeaddrinfo(result);
        } else {
            cout << "DNS lookup failed!\n";
        }
    }

    else if (choice == 2) {
        char ip[INET_ADDRSTRLEN];

        cout << "Enter IP address: ";
        cin >> ip;

        struct sockaddr_in addr = {};
        addr.sin_family = AF_INET;

        if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
            cout << "Invalid IP address!\n";
        } else {
            char hostname[NI_MAXHOST];

            int status = getnameinfo(
                (struct sockaddr *)&addr,
                sizeof(addr),
                hostname,
                sizeof(hostname),
                NULL,
                0,
                NI_NAMEREQD
            );

            if (status == 0) {
                cout << "Domain Name: " << hostname << endl;
            } else {
                cout << "Reverse DNS lookup failed!\n";
                cout << "No PTR record found for this IP.\n";
            }
        }
    }

    else {
        cout << "Invalid choice!\n";
    }

    WSACleanup();
    return 0;
}
