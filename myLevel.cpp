#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric>
#include <thread>

// Function to allocate a 2D array of floats

void float2d() {
    int rows = 5, cols = 10;
    float **arr = new float*[rows];
    for (int i = 0; i < rows; ++i) {
        arr[i] = new float[cols];
    }

    std::cout << "Array allocated with " << rows << " rows and " << cols << " columns." << std::endl;

    // Deallocate memory
    for (int i = 0; i < rows; ++i) {
        delete[] arr[i];
    }
    delete[] arr;
}

// template <typename T>
// std::optional<T> maxElement(const std::vector<T>& vec) {
//     if (vec.empty()) return std::nullopt;
//     return *std::max_element(vec.begin(), vec.end());
// }

template <typename T>
void maxElement(const std::vector<T>& vec) {
    if (vec.empty()) {
        throw std::invalid_argument("Vector is empty");
    }

    std::cout << *std::max_element(vec.begin(), vec.end());
}

template <typename T>
void sumElements(const std::vector<T>& vec) {
    std::cout << std::accumulate(vec.begin(), vec.end(), T{});
}

int main() {
    std::vector<int> vec = {1, 2, 3, 4, 5};
    std::thread t1(maxElement<int>, std::ref(vec));
    std::thread t2(sumElements<int>, std::ref(vec));
    t1.join();
    t2.join();

    return 0;
}