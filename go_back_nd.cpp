
#include <iostream>
#include <algorithm>
using namespace std;

int main() {
    int n, windowSize, lostFrame;

    cout << "===== GO-BACK-N ARQ PROTOCOL =====\n";

    cout << "Enter total number of frames: ";
    cin >> n;

    cout << "Enter sender window size: ";
    cin >> windowSize;

    if (n <= 0 || windowSize <= 0 || windowSize > n) {
        cout << "Invalid input!\n";
        return 0;
    }

    cout << "Enter frame number to lose (0 for no loss): ";
    cin >> lostFrame;

    if (lostFrame < 0 || lostFrame > n) {
        cout << "Invalid frame number!\n";
        return 0;
    }

    int base = 1;
    bool lossInjected = false;

    while (base <= n) {
        int endFrame = min(base + windowSize - 1, n);
        int expectedFrame = base;

        cout << "\n----------------------------------\n";
        cout << "Sender Window: Frames "
             << base << " to " << endFrame << endl;

        cout << "\nSender: Transmitting frames...\n";

        // Sender transmits all frames in the window
        for (int frame = base; frame <= endFrame; frame++) {
            cout << "Sender: Sending Frame " << frame << endl;

            if (frame == lostFrame && !lossInjected) {
                cout << "Network: Frame " << frame << " lost!\n";
                lossInjected = true;
                continue;
            }

            if (frame == expectedFrame) {
                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";

                expectedFrame++;
            } else {
                cout << "Receiver: Out-of-order Frame "
                     << frame << " discarded.\n";
            }
        }

        // Receiver sends cumulative acknowledgement
        cout << "\nReceiver: Sending ACK "
             << expectedFrame << endl;

        if (expectedFrame <= endFrame) {
            cout << "\nSender: Timeout occurred!\n";
            cout << "Sender: Go-Back-N retransmission starts "
                 << "from Frame " << expectedFrame << endl;

            // Retransmit all unacknowledged frames
            for (int frame = expectedFrame; frame <= endFrame; frame++) {
                cout << "\nSender: Retransmitting Frame "
                     << frame << endl;

                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";
            }

            cout << "\nReceiver: Sending cumulative ACK "
                 << endFrame + 1 << endl;

            base = endFrame + 1;
        } else {
            cout << "Sender: All frames in this window acknowledged.\n";
            base = endFrame + 1;
        }
    }

    cout << "\n==================================\n";
    cout << "All frames transmitted successfully!\n";

    return 0;
}
