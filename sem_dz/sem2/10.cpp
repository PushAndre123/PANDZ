#include <iostream>
#include <cmath>
using namespace std;

int main() {
    const double gravity = 9.81;

    double mass, wingArea, airspeed, airDensity, liftCoefficient, height;
    double Tmin, Tmax, dT;

    cout << "Enter mass:\n";
    cin >> mass;

    cout << "Enter wingArea:\n";
    cin >> wingArea;

    cout << "Enter airspeed:\n";
    cin >> airspeed;

    cout << "Enter airDensity:\n";
    cin >> airDensity;

    cout << "Enter liftCoefficient:\n";
    cin >> liftCoefficient;

    cout << "Enter height height:\n";
    cin >> height;

    cout << "Enter Tmin:\n";
    cin >> Tmin;

    cout << "Enter Tmax:\n";
    cin >> Tmax;

    cout << "Enter dT:\n";
    cin >> dT;

    double liftForce = 0.5 * airDensity * airspeed * airspeed * wingArea * liftCoefficient;

    double bestT = 0;
    double bestTime = -1;

    for (double thrustForce = Tmin; thrustForce <= Tmax; thrustForce += dT) {
        double verticalAcceleration = (liftForce + thrustForce - mass * gravity) / mass;

        if (verticalAcceleration > 0 && height > 0) {
            double timeToReachHeight = sqrt(2.0 * height / verticalAcceleration);

            if (bestTime < 0 || timeToReachHeight < bestTime) {
                bestTime = timeToReachHeight;
                bestT = thrustForce;
            }
        }
    }

    if (bestTime < 0) {
        cout << "cannot climb\n";
    } else {
        cout << "Best thrustForce = " << bestT << "\n";
        cout << "Min time timeToReachHeight = " << bestTime << "\n";
    }

    return 0;
}
