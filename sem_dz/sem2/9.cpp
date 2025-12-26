#include <iostream>
using namespace std;

struct Aircraft {
    double mass, wingArea, thrustForce, liftCoefficient, dragCoefficient;
    double liftForce, dragForce, horizontalAcceleration;
    int id;
};

int main() {
    int N;
    double airspeed, airDensity;

    cout << "Enter N:\n";
    cin >> N;

    cout << "Enter airspeed:\n";
    cin >> airspeed;

    cout << "Enter airDensity:\n";
    cin >> airDensity;

    Aircraft horizontalAcceleration[100];

    for (int i = 0; i < N; i++) {
        horizontalAcceleration[i].id = i + 1;

        cout << "Aircraft " << horizontalAcceleration[i].id << "\n";

        cout << "Enter mass:\n";
        cin >> horizontalAcceleration[i].mass;

        cout << "Enter wingArea:\n";
        cin >> horizontalAcceleration[i].wingArea;

        cout << "Enter thrustForce:\n";
        cin >> horizontalAcceleration[i].thrustForce;

        cout << "Enter liftCoefficient:\n";
        cin >> horizontalAcceleration[i].liftCoefficient;

        cout << "Enter dragCoefficient:\n";
        cin >> horizontalAcceleration[i].dragCoefficient;

        horizontalAcceleration[i].liftForce = 0.5 * airDensity * airspeed * airspeed * horizontalAcceleration[i].wingArea * horizontalAcceleration[i].liftCoefficient;
        horizontalAcceleration[i].dragForce = 0.5 * airDensity * airspeed * airspeed * horizontalAcceleration[i].wingArea * horizontalAcceleration[i].dragCoefficient;
        horizontalAcceleration[i].horizontalAcceleration = (horizontalAcceleration[i].thrustForce - horizontalAcceleration[i].dragForce) / horizontalAcceleration[i].mass;
    }

    int fastestIndex = 0;
    for (int i = 1; i < N; i++) {
        if (horizontalAcceleration[i].horizontalAcceleration > horizontalAcceleration[fastestIndex].horizontalAcceleration) fastestIndex = i;
    }

    for (int i = 0; i < N; i++) {
        cout << "Aircraft " << horizontalAcceleration[i].id << ":\n";
        cout << "liftForce = " << horizontalAcceleration[i].liftForce << "\n";
        cout << "dragForce = " << horizontalAcceleration[i].dragForce << "\n";
        cout << "acceleration horizontalAcceleration = " << horizontalAcceleration[i].horizontalAcceleration << "\n";
    }

    cout << "Max acceleration aircraft: " << horizontalAcceleration[fastestIndex].id << "\n";

    return 0;
}
