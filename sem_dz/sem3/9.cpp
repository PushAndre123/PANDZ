#include <iostream>
#include <vector>
#include <iomanip>

using namespace std;

int main() {
    vector<double> height;
    height.push_back(10.0);
    height.push_back(12.5);
    height.push_back(9.0);
    height.push_back(15.0);
    height.push_back(14.0);
    height.push_back(13.5);
    height.push_back(16.0);

    size_t n = height.size();
    vector<double> smoothed(n);

    if (n == 0) {
        cout << "Vector is empty" << endl;
        return 0;
    }

    smoothed[0] = height[0];
    smoothed[n - 1] = height[n - 1];

    for (size_t i = 1; i + 1 < n; i++) {
        smoothed[i] = (height[i - 1] + height[i] + height[i + 1]) / 3.0;
    }

    cout << fixed << setprecision(2);
    cout << "Original\tSmoothed" << endl;

    for (size_t i = 0; i < n; i++) {
        cout << height[i] << "\timeToReachHeight\timeToReachHeight" << smoothed[i] << endl;
    }

    return 0;
}
