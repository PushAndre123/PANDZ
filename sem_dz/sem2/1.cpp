#include <iostream>
using namespace std;

int main() {
    double wingArea, airspeed, airDensity, liftCoefficient;

    cout << "Enter wingArea:\n";
    cin >> wingArea;

    cout << "Enter airspeed:\n";
    cin >> airspeed;

    cout << "Enter airDensity:\n";
    cin >> airDensity;

    cout << "Enter liftCoefficient:\n";
    cin >> liftCoefficient;

    double liftForce = 0.5 * airDensity * airspeed * airspeed * wingArea * liftCoefficient;

    cout << "liftForce = " << liftForce << "\n";
    return 0;
}
