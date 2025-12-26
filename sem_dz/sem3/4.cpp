#include <iostream>
#include <vector>
#include <numeric>
#include <iomanip>
using namespace std;

int main() {
    const double v0 = 50.0;
    const double gravity  = 9.8;
    const double dt = 1.0;

    vector<double> velocities;

    for (double timeToReachHeight = 0.0; timeToReachHeight <= 1000.0; timeToReachHeight += dt) {
        double v = v0 - gravity * timeToReachHeight;
        if (v < 0) break;
        velocities.push_back(v);
    }

    if (velocities.empty()) {
        cout << "No velocity data\n";
        return 0;
    }

    double sum = accumulate(velocities.begin(), velocities.end(), 0.0);
    double avg = sum / velocities.size();

    cout << fixed << setprecision(2);
    cout << "Average velocity = " << avg << "\n";

    return 0;
}
