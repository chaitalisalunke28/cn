
#include <iostream>
#include <string>
using namespace std;

// a) Unipolar NRZ
void unipolarNRZ(string bits) {
    cout << "\nUnipolar NRZ: ";
    for (char bit : bits) {
        if (bit == '1')
            cout << "+1 ";
        else
            cout << "0 ";
    }
}

// b) Polar NRZ-L
void polarNRZ(string bits) {
    cout << "\nPolar NRZ: ";
    for (char bit : bits) {
        if (bit == '1')
            cout << "+1 ";
        else
            cout << "-1 ";
    }
}

// c) NRZ Inverted (NRZ-I)
void nrzInverted(string bits) {
    int level = -1;  // Initial level
    cout << "\nNRZ-I: ";

    for (char bit : bits) {
        if (bit == '1')
            level = -level;

        cout << level << " ";
    }
}

// d) Bipolar AMI
void bipolarNRZ(string bits) {
    int level = -1;
    cout << "\nBipolar AMI: ";

    for (char bit : bits) {
        if (bit == '1') {
            level = -level;
            cout << level << " ";
        }
        else {
            cout << "0 ";
        }
    }
}

// e) Manchester Encoding
void manchester(string bits) {
    cout << "\nManchester: ";

    for (char bit : bits) {
        if (bit == '1')
            cout << "-1 +1 ";
        else
            cout << "+1 -1 ";
    }
}

// f) Differential Manchester Encoding
void differentialManchester(string bits) {
    int level = 1;  // Initial level HIGH

    cout << "\nDifferential Manchester: ";

    for (char bit : bits) {
        // 0 = transition at beginning
        if (bit == '0')
            level = -level;

        cout << level << " ";

        // Mandatory transition in middle
        level = -level;

        cout << level << " ";
    }
}

int main() {
    string bits;

    cout << "Enter binary data: ";
    cin >> bits;

    // Validate input
    for (char bit : bits) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid binary input!";
            return 0;
        }
    }

    unipolarNRZ(bits);
    polarNRZ(bits);
    nrzInverted(bits);
    bipolarNRZ(bits);
    manchester(bits);
    differentialManchester(bits);

    cout << endl;
    return 0;
}
