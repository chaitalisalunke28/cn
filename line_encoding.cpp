
#include <iostream>
#include <string>
using namespace std;

// 1. Unipolar NRZ
void unipolar(string data) {
    cout << "\nUnipolar NRZ: ";
    for (char bit : data)
        cout << (bit == '1' ? "+V " : "0  ");
    cout << endl;
}

// 2. Polar NRZ-L
void polarNRZ(string data) {
    cout << "\nPolar NRZ-L: ";
    for (char bit : data)
        cout << (bit == '1' ? "+V " : "-V ");
    cout << endl;
}

// 3. NRZ-I
void nrzi(string data) {
    int level = -1;  // Initial level
    cout << "\nNRZ-I: ";

    for (char bit : data) {
        if (bit == '1')
            level = -level;

        cout << (level == 1 ? "+V " : "-V ");
    }
    cout << endl;
}

// 4. Bipolar AMI
void bipolar(string data) {
    int last = -1;

    cout << "\nBipolar AMI: ";

    for (char bit : data) {
        if (bit == '1') {
            last = -last;
            cout << (last == 1 ? "+V " : "-V ");
        } else {
            cout << "0  ";
        }
    }
    cout << endl;
}

// 5. Manchester Encoding
void manchester(string data) {
    cout << "\nManchester: ";

    for (char bit : data) {
        if (bit == '1')
            cout << "-V +V ";
        else
            cout << "+V -V ";
    }
    cout << endl;
}

// 6. Differential Manchester
void differentialManchester(string data) {
    int level = 1;  // Initial level HIGH

    cout << "\nDifferential Manchester: ";

    for (char bit : data) {
        // 0 means transition at beginning
        if (bit == '0')
            level = -level;

        // First half
        cout << (level == 1 ? "+V " : "-V ");

        // Always transition in middle
        level = -level;

        // Second half
        cout << (level == 1 ? "+V " : "-V ");
    }
    cout << endl;
}

int main() {
    string data;
    int choice;

    cout << "Enter binary data: ";
    cin >> data;

    // Validate binary input
    for (char bit : data) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid input! Enter only 0 and 1.";
            return 0;
        }
    }

    cout << "\n--- LINE ENCODING MENU ---\n";
    cout << "1. Unipolar NRZ\n";
    cout << "2. Polar NRZ-L\n";
    cout << "3. NRZ-I\n";
    cout << "4. Bipolar AMI\n";
    cout << "5. Manchester\n";
    cout << "6. Differential Manchester\n";
    cout << "7. Display All\n";

    cout << "\nEnter choice: ";
    cin >> choice;

    switch (choice) {
        case 1: unipolar(data); break;
        case 2: polarNRZ(data); break;
        case 3: nrzi(data); break;
        case 4: bipolar(data); break;
        case 5: manchester(data); break;
        case 6: differentialManchester(data); break;

        case 7:
            unipolar(data);
            polarNRZ(data);
            nrzi(data);
            bipolar(data);
            manchester(data);
            differentialManchester(data);
            break;

        default:
            cout << "Invalid choice!";
    }

    return 0;
}
