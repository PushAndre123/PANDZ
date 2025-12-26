#include <iostream>
using namespace std;

int main() {
    int n;
    double wingArea, liftCoefficient;

    cout << "Enter number of steps n:\n";
    cin >> n;

    cout << "Enter wing area wingArea:\n";
    cin >> wingArea;

    cout << "Enter lift coefficient liftCoefficient:\n";
    cin >> liftCoefficient;

    double airspeed[1000];
    double airDensity[1000];

    cout << "Enter speeds airspeed (n numbers):\n";
    for (int i = 0; i < n; i++) cin >> airspeed[i];

    cout << "Enter densities airDensity (n numbers):\n";
    for (int i = 0; i < n; i++) cin >> airDensity[i];

    cout << "Step | Speed | Density | Lift\n";

    for (int i = 0; i < n; i++) {
        double liftForce = 0.5 * airDensity[i] * airspeed[i] * airspeed[i] * wingArea * liftCoefficient;
        cout << (i + 1) << " | " << airspeed[i] << " | " << airDensity[i] << " | " << liftForce << "\n";
    }

    return 0;
}
