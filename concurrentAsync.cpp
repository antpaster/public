#include <iostream>
#include <vector>
#include <algorithm>
#include <numeric>
#include <future>

int main() {
    std::vector<int> vec = {1, 2, 3, 4, 5};
    auto fut1 = std::async(std::launch::async, [&] { 
        return *std::max_element(vec.begin(), vec.end()); 
    });

    auto fut2 = std::async(std::launch::async, [&] { 
        return std::accumulate(vec.begin(), vec.end(), 0); 
    });

    std::cout << "Max element: " << fut1.get() << std::endl;
    std::cout << "Sum: " << fut2.get() << std::endl;
}
