#include <iostream>
#include <vector>
#include <thread>
#include <numeric>
#include <algorithm>

// Compute max element
template <typename T>
void maxElement(const std::vector<T>& vec, T& result) {
    result = *std::max_element(vec.begin(), vec.end());
}

// Compute sum of elements
template <typename T>
void sumElements(const std::vector<T>& vec, T& result) {
    result = std::accumulate(vec.begin(), vec.end(), T{});
}

int main() {
    std::vector<int> vec = {1, 2, 3, 4, 5};
    int maxVal, sumVal;

    std::thread t1(maxElement<int>, std::cref(vec), std::ref(maxVal));
    std::thread t2(sumElements<int>, std::cref(vec), std::ref(sumVal));

    t1.join();
    t2.join();

    std::cout << "Max element: " << maxVal << std::endl;
    std::cout << "Sum of elements: " << sumVal << std::endl;

    return 0;
}
