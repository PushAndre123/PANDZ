#include <iostream>
#include <cmath>
using namespace std;

struct Aircraft {
    double mass;
    double thrustForce;
    double liftCoefficient;
    double dragCoefficient;

    double liftForce;
    double verticalAcceleration;
    double timeToReachHeight;

    int id;
};

int main() {
    const double gravity = 9.81;

    int n;
    double height, airspeed, airDensity, wingArea;

    cout << "Enter number of aircraft n:\n";
    cin >> n;

    cout << "Enter height height:\n";
    cin >> height;

    cout << "Enter speed airspeed:\n";
    cin >> airspeed;

    cout << "Enter air density airDensity:\n";
    cin >> airDensity;

    cout << "Enter wing area wingArea:\n";
    cin >> wingArea;

    Aircraft a[100];

    for (int i = 0; i < n; i++) {
        a[i].id = i + 1;

        cout << "Aircraft " << a[i].id << "\n";

        cout << "Enter mass mass:\n";
        cin >> a[i].mass;

        cout << "Enter thrust thrustForce:\n";
        cin >> a[i].thrustForce;

        cout << "Enter liftCoefficient:\n";
        cin >> a[i].liftCoefficient;

        cout << "Enter dragCoefficient:\n";
        cin >> a[i].dragCoefficient;

        a[i].liftForce = 0.5 * airDensity * airspeed * airspeed * wingArea * a[i].liftCoefficient;
        a[i].verticalAcceleration = (a[i].liftForce - a[i].mass * gravity) / a[i].mass;

        if (height > 0 && a[i].verticalAcceleration > 0) a[i].timeToReachHeight = sqrt(2.0 * height / a[i].verticalAcceleration);
        else a[i].timeToReachHeight = -1;
    }

    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            bool left_bad = (a[j].timeToReachHeight < 0);
            bool right_bad = (a[j + 1].timeToReachHeight < 0);

            bool need_swap = false;

            if (left_bad && !right_bad) {
                need_swap = true;
            } else if (!left_bad && !right_bad && a[j].timeToReachHeight > a[j + 1].timeToReachHeight) {
                need_swap = true;
            }

            if (need_swap) {
                Aircraft tmp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = tmp;
            }
        }
    }

    cout << "Sorted results (by climb time):\n";

    for (int i = 0; i < n; i++) {
        cout << "Aircraft " << a[i].id << ": ";

        if (a[i].timeToReachHeight < 0) {
            cout << "cannot climb (verticalAcceleration = " << a[i].verticalAcceleration << ")\n";
        } else {
            cout << "verticalAcceleration = " << a[i].verticalAcceleration << ", timeToReachHeight = " << a[i].timeToReachHeight << "\n";
        }
    }

    return 0;
}
