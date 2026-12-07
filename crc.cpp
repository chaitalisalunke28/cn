
#include <iostream>
#include <string>
using namespace std;

// Performs modulo-2 binary division
string mod2div(string dividend, string divisor) {
    int n = dividend.length();
    int m = divisor.length();

    for (int i = 0; i <= n - m; i++) {
        if (dividend[i] == '1') {
            for (int j = 0; j < m; j++) {
                dividend[i + j] =
                    (dividend[i + j] == divisor[j]) ? '0' : '1';
            }
        }
    }

    return dividend.substr(n - m + 1);
}

int main() {
    string data, generator;

    cout << "Enter data bits: ";
    cin >> data;

    cout << "Enter generator bits: ";
    cin >> generator;

    // Validate binary input
    for (char c : data) {
        if (c != '0' && c != '1') {
            cout << "Invalid data bits!\n";
            return 0;
        }
    }

    for (char c : generator) {
        if (c != '0' && c != '1') {
            cout << "Invalid generator bits!\n";
            return 0;
        }
    }

    if (generator.length() < 2 ||
        generator[0] != '1' ||
        generator.back() != '1') {
        cout << "Invalid generator!\n";
        return 0;
    }

    // Append zeros to data
    string appendedData =
        data + string(generator.length() - 1, '0');

    // Calculate CRC remainder
    string crc = mod2div(appendedData, generator);

    // Generate transmitted codeword
    string codeword = data + crc;

    cout << "\n--- SENDER SIDE ---\n";
    cout << "Original Data: " << data << endl;
    cout << "Generator: " << generator << endl;
    cout << "CRC Remainder: " << crc << endl;
    cout << "Transmitted Codeword: " << codeword << endl;

    // Simulate transmission error
    string received = codeword;
    int position;

    cout << "\nEnter bit position to introduce error (0 for no error): ";
    cin >> position;

    if (position < 0 || position > (int)received.length()) {
        cout << "Invalid position!\n";
        return 0;
    }

    if (position != 0) {
        int index = position - 1;
        received[index] =
            (received[index] == '0') ? '1' : '0';
    }

    cout << "\n--- RECEIVER SIDE ---\n";
    cout << "Received Data: " << received << endl;

    // Check received codeword
    string remainder = mod2div(received, generator);

    cout << "Receiver Remainder: " << remainder << endl;

    bool error = (remainder.find('1') != string::npos);

    if (error) {
        cout << "\nERROR DETECTED!\n";
        cout << "Receiver requests retransmission.\n";

        // Simulate retransmission
        received = codeword;
        cout << "Retransmitted Codeword: " << received << endl;

        string newRemainder = mod2div(received, generator);

        if (newRemainder.find('1') == string::npos) {
            cout << "Retransmission successful. Data accepted.\n";
        }
    } else {
        cout << "\nNO ERROR DETECTED!\n";
        cout << "Data accepted successfully.\n";
    }

    return 0;
}
