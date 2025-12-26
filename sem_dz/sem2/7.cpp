#include <iostream>
using namespace std;

int main() {
    double mass, thrustForce, dragForce;

    cout << "Enter mass mass:\n";
    cin >> mass;

    cout << "Enter thrust thrustForce:\n";
    cin >> thrustForce;

    cout << "Enter drag dragForce:\n";
    cin >> dragForce;

    double horizontalAcceleration = (thrustForce - dragForce) / mass;

    cout << "horizontalAcceleration = " << horizontalAcceleration << "\n";

    if (horizontalAcceleration > 0.5) {
        cout << "Mode: climb\n";
    } else if (horizontalAcceleration >= 0) {
        cout << "Mode: level flight\n";
    } else {
        cout << "Mode: descent\n";
    }

    return 0;
}
