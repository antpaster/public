#include <bits/stdc++.h>
using namespace std;

// Objective function to minimize
double objective(double x) {
    // return x * x + 4 * cos(x);
    return x * x * x - 3 * x;
}

// Generate a random neighbor near current x
double neighbor(double x) {
    double step = ((rand() % 2001) - 1000) / 1000.0; // random in [-1, 1]
    return x + step;
}

int main() {
    srand(time(0));

    // Initial solution
    // double x = ((rand() % 2001) - 1000) / 100.0; // start in [-10, 10]
    double x = ((rand() % 4001) - 2000) / 100.0; // start in [-2, 2]
    double fx = objective(x);

    for (int iSolution = 0; iSolution < 5; iSolution++) {
        // SA parameters
        double T = 1000.0;     // Initial temperature
        double Tmin = 1e-3;    // Final temperature
        double alpha = 0.99;   // Cooling rate
        int iterations = 1000; // Iterations per temperature step
        
        while (T > Tmin) {
            for (int i = 0; i < iterations; i++) {
                double newX = neighbor(x);
                double newFx = objective(newX);

                double delta = newFx - fx;

                if (delta < 0) {
                    // Better solution, accept it
                    x = newX;
                    fx = newFx;
                } else {
                    // Worse solution, accept with probability
                    double prob = exp(-delta / T);
                    if (((double) rand() / RAND_MAX) < prob) {
                        x = newX;
                        fx = newFx;
                    }
                }
            }
            // Cool down
            T *= alpha;
        }

        cout << "Iteration " << iSolution << ", best solution found: x = " << x << ", f(x) = " << fx << endl;
    }
    return 0;
}
