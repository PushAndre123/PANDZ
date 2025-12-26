#include <iostream>
using namespace std;

double drag(double referenceArea, double airspeed, double airDensity, double dragCoefficient) {
    return 0.5 * airDensity * airspeed * airspeed * referenceArea * dragCoefficient;
}

int main() {
    double referenceArea, airspeed, airDensity, dragCoefficient;

    cout << "Enter referenceArea:\n";
    cin >> referenceArea;

    cout << "Enter airspeed:\n";
    cin >> airspeed;

    cout << "Enter airDensity:\n";
    cin >> airDensity;

    cout << "Enter dragCoefficient:\n";
    cin >> dragCoefficient;

    double dragForce = drag(referenceArea, airspeed, airDensity, dragCoefficient);

    cout << "dragForce = " << dragForce << "\n";
    return 0;
}
