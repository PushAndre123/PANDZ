#include <iostream>
#include <cmath>
using namespace std;

struct Plane {
    double mass, wingArea, thrustForce, liftCoefficient, dragCoefficient;
    double liftForce, dragForce, horizontalAcceleration, verticalAcceleration, climbTime;
};

int main() {
    const double gravity = 9.81;

    double airspeed, airDensity, targetHeight;
    cout << "Enter airspeed:\n";
    cin >> airspeed;

    cout << "Enter airDensity:\n";
    cin >> airDensity;

    cout << "Enter targetHeight:\n";
    cin >> targetHeight;

    Plane planes[3];

    for (int i = 0; i < 3; i++) {
        cout << "Plane " << (i + 1) << "\n";

        cout << "Enter mass:\n";
        cin >> planes[i].mass;

        cout << "Enter wingArea:\n";
        cin >> planes[i].wingArea;

        cout << "Enter thrustForce:\n";
        cin >> planes[i].thrustForce;

        cout << "Enter liftCoefficient:\n";
        cin >> planes[i].liftCoefficient;

        cout << "Enter dragCoefficient:\n";
        cin >> planes[i].dragCoefficient;

        planes[i].liftForce  = 0.5 * airDensity * airspeed * airspeed * planes[i].wingArea * planes[i].liftCoefficient;
        planes[i].dragForce  = 0.5 * airDensity * airspeed * airspeed * planes[i].wingArea * planes[i].dragCoefficient;
        planes[i].horizontalAcceleration  = (planes[i].thrustForce - planes[i].dragForce) / planes[i].mass;
        planes[i].verticalAcceleration = (planes[i].liftForce - planes[i].mass * gravity) / planes[i].mass;

        if (targetHeight > 0 && planes[i].verticalAcceleration > 0) {
            planes[i].climbTime = sqrt(2.0 * targetHeight / planes[i].verticalAcceleration);
        } else {
            planes[i].climbTime = -1; // cannot climb
        }
    }

    for (int i = 0; i < 3; i++) {
        cout << "Plane " << (i + 1) << ":\n";
        cout << "liftForce = " << planes[i].liftForce << "\n";
        cout << "dragForce = " << planes[i].dragForce << "\n";
        cout << "horizontalAcceleration = " << planes[i].horizontalAcceleration << "\n";
        cout << "verticalAcceleration = " << planes[i].verticalAcceleration << "\n";

        if (planes[i].climbTime < 0) cout << "climbTime = cannot climb\n";
        else cout << "climbTime = " << planes[i].climbTime << "\n";
    }

    int fastestIndex = -1;
    double minimumTime = 1e100;

    for (int i = 0; i < 3; i++) {
        if (planes[i].climbTime >= 0 && planes[i].climbTime < minimumTime) {
            minimumTime = planes[i].climbTime;
            fastestIndex = i;
        }
    }

    if (fastestIndex == -1) {
        cout << "No plane can climb to height targetHeight\n";
    } else {
        cout << "Fastest plane is: " << (fastestIndex + 1) << "\n";
    }

    return 0;
}
