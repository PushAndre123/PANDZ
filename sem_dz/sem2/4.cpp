#include <iostream>
#include <cmath>
using namespace std;

int main() {
    double verticalAcceleration, height;

    cout << "Enter vertical acceleration verticalAcceleration:\n";
    cin >> verticalAcceleration;

    cout << "Enter height height:\n";
    cin >> height;

    if (verticalAcceleration <= 0 || height <= 0) {
        cout << "Input error\n";
        return 0;
    }

    double timeToReachHeight = sqrt(2 * height / verticalAcceleration);

    cout << "Time timeToReachHeight = " << timeToReachHeight << "\n";
    return 0;
}
