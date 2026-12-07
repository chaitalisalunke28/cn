
#include <iostream>
#include <vector>
#include <string>
using namespace std;

// Check whether position is a power of 2
bool isPowerOfTwo(int x) {
    return (x & (x - 1)) == 0;
}

// Generate Hamming code
vector<int> encode(string data) {
    int m = data.length();
    int r = 0;

    // Calculate number of parity bits
    while ((1 << r) < (m + r + 1))
        r++;

    int n = m + r;
    vector<int> code(n + 1, 0);

    // Place data bits in non-parity positions
    int j = 0;
    for (int i = 1; i <= n; i++) {
        if (!isPowerOfTwo(i)) {
            code[i] = data[j++] - '0';
        }
    }

    // Calculate even parity bits
    for (int p = 1; p <= n; p *= 2) {
        int parity = 0;

        for (int i = 1; i <= n; i++) {
            if (i & p)
                parity ^= code[i];
        }

        code[p] = parity;
    }

    return code;
}

// Display codeword
void display(vector<int> code) {
    for (int i = 1; i < code.size(); i++)
        cout << code[i];
    cout << endl;
}

// Detect and correct error
void detectAndCorrect(vector<int>& code) {
    int n = code.size() - 1;
    int syndrome = 0;

    // Calculate syndrome
    for (int p = 1; p <= n; p *= 2) {
        int parity = 0;

        for (int i = 1; i <= n; i++) {
            if (i & p)
                parity ^= code[i];
        }

        if (parity)
            syndrome += p;
    }

    cout << "\nSyndrome = " << syndrome << endl;

    if (syndrome == 0) {
        cout << "No error detected!\n";
    }
    else if (syndrome <= n) {
        cout << "Error detected at position: "
             << syndrome << endl;

        // Correct the incorrect bit
        code[syndrome] ^= 1;

        cout << "Error corrected successfully!\n";
    }
    else {
        cout << "Invalid syndrome!\n";
    }
}

int main() {
    string data;

    cout << "Enter 7 or 8 bit binary data: ";
    cin >> data;

    // Validate input
    if (data.length() != 7 && data.length() != 8) {
        cout << "Enter exactly 7 or 8 bits!";
        return 0;
    }

    for (char c : data) {
        if (c != '0' && c != '1') {
            cout << "Invalid binary input!";
            return 0;
        }
    }

    // Encoding
    vector<int> code = encode(data);

    cout << "\nOriginal Data: " << data;
    cout << "\nHamming Code: ";
    display(code);

    // Simulate error
    int pos;
    cout << "\nEnter error position (0 for no error): ";
    cin >> pos;

    if (pos < 0 || pos >= code.size()) {
        cout << "Invalid position!";
        return 0;
    }

    if (pos != 0)
        code[pos] ^= 1;

    cout << "\nReceived Code: ";
    display(code);

    // Error detection and correction
    detectAndCorrect(code);

    cout << "\nCorrected Code: ";
    display(code);

    // Extract original data
    cout << "\nRecovered Data: ";
    for (int i = 1; i < code.size(); i++) {
        if (!isPowerOfTwo(i))
            cout << code[i];
    }

    cout << endl;

    return 0;
}
