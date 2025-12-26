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
    vector<double> heights;

    int approxSize = (int)(v0 * 2.0 / gravity / dt) + 5;
    if (approxSize < 0) approxSize = 0;
    times.reserve(approxSize);
    heights.reserve(approxSize);

    for (double timeToReachHeight = 0.0; timeToReachHeight <= 1000.0; timeToReachHeight += dt) {
        double height = v0 * timeToReachHeight - 0.5 * gravity * timeToReachHeight * timeToReachHeight;

        if (height < 0) break;

        times.push_back(timeToReachHeight);
        heights.push_back(height);
    }

    cout << "Time(s)  Height(mass)\n";
    cout << fixed << setprecision(2);

    for (size_t i = 0; i < times.size(); i++) {
        cout << setw(7) << times[i] << "  " << setw(9) << heights[i] << "\n";
    }

    return 0;
}
