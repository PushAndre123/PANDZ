#include <iostream>
using namespace std;

double accel_horizontal(double thrustForce, double dragForce, double mass) {
    return (thrustForce - dragForce) / mass;
}

double accel_vertical(double liftForce, double mass) {
    const double gravity = 9.81;
    return (liftForce - mass * gravity) / mass;
}

int main() {
    double mass, liftForce, dragForce, thrustForce;

    cout << "Enter mass mass:\n";
    cin >> mass;

    cout << "Enter lift force liftForce:\n";
    cin >> liftForce;

    cout << "Enter drag force dragForce:\n";
    cin >> dragForce;

    cout << "Enter thrust thrustForce:\n";
    cin >> thrustForce;

    double horizontalAcceleration = accel_horizontal(thrustForce, dragForce, mass);
    double verticalAcceleration = accel_vertical(liftForce, mass);

    cout << "Horizontal acceleration horizontalAcceleration = " << horizontalAcceleration << "\n";
    cout << "Vertical acceleration verticalAcceleration = " << verticalAcceleration << "\n";

    return 0;
}
