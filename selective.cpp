
#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

int main() {
    int n, windowSize, lostFrame;

    cout << "===== SELECTIVE REPEAT ARQ =====\n";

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

    // Track acknowledged and received frames
    vector<bool> acked(n + 1, false);
    vector<bool> received(n + 1, false);

    int base = 1;
    int expectedFrame = 1;

    bool lossInjected = false;

    while (base <= n) {

        int endFrame = min(base + windowSize - 1, n);

        cout << "\n----------------------------------\n";
        cout << "Sender Window: Frames "
             << base << " to " << endFrame << endl;

        cout << "\nSender: Transmitting frames...\n";

        // Send all frames in the current window
        for (int frame = base; frame <= endFrame; frame++) {

            cout << "\nSender: Sending Frame "
                 << frame << endl;

            // Simulate one frame loss
            if (frame == lostFrame && !lossInjected) {
                cout << "Network: Frame " << frame
                     << " lost!\n";

                lossInjected = true;
                continue;
            }

            // Receiver receives and buffers the frame
            received[frame] = true;

            if (frame == expectedFrame) {
                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";
            }
            else {
                cout << "Receiver: Frame " << frame
                     << " received out of order.\n";

                cout << "Receiver: Buffering Frame "
                     << frame << endl;
            }

            // Individual acknowledgement
            cout << "Receiver: Sending ACK "
                 << frame << endl;

            acked[frame] = true;

            // Move expected frame when missing frames arrive
            while (expectedFrame <= n &&
                   received[expectedFrame]) {
                expectedFrame++;
            }
        }

        // Retransmit only unacknowledged frames
        cout << "\nChecking acknowledgements...\n";

        for (int frame = base; frame <= endFrame; frame++) {

            if (!acked[frame]) {

                cout << "\nSender: ACK not received for Frame "
                     << frame << endl;

                cout << "Sender: Timeout! Retransmitting Frame "
                     << frame << endl;

                // Retransmission
                received[frame] = true;

                cout << "Receiver: Frame " << frame
                     << " received successfully.\n";

                cout << "Receiver: Sending ACK "
                     << frame << endl;

                acked[frame] = true;

                // Deliver buffered frames in order
                while (expectedFrame <= n &&
                       received[expectedFrame]) {
                    expectedFrame++;
                }
            }
        }

        cout << "\nSender: All frames in this window "
             << "acknowledged.\n";

        // Slide the sender window
        base = endFrame + 1;
    }

    cout << "\n==================================\n";
    cout << "All frames transmitted successfully!\n";

    return 0;
}
