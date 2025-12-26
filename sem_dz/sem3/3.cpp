#include <iostream>
#include <vector>
#include <iomanip>
using namespace std;

int main() {
    const double v0 = 50.0;
    const double gravity  = 9.8;
    const double dt = 1.0;

    if (v0 <= 0) {
        cout << "Warning: v0 must be positive\n";
        return 0;
    }

    vector<double> times;
    vector<double> velocities;

    int approxSize = (int)(v0 / gravity / dt) + 5;
    if (approxSize < 0) approxSize = 0;
    times.reserve(approxSize);
    velocities.reserve(approxSize);

    for (double timeToReachHeight = 0.0; timeToReachHeight <= 1000.0; timeToReachHeight += dt) {
        double v = v0 - gravity * timeToReachHeight;

        if (v < 0) break;

        times.push_back(timeToReachHeight);
        velocities.push_back(v);
    }

    cout << "Time(s)  Velocity(mass/s)\n";
    cout << fixed << setprecision(2);

    for (size_t i = 0; i < times.size(); i++) {
        cout << setw(7) << times[i] << "  " << setw(13) << velocities[i] << "\n";
    }

    return 0;
}
