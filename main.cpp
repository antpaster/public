#include <iostream>
#include <future>
#include <list>
#include <vector>
#include <map>
#include <functional>
#include <type_traits>
#include <numeric>
#include <utility>

template<class T>
struct CustomEl
{
    CustomEl(T val) : val_(val) {}
    CustomEl(const CustomEl & ce) = delete;

    T val_;
};

int getElement(int i){ return i; }
template<class T>
auto plus(T i1, T i2) -> decltype(i1 + i2){ return i1 + i2; }

bool isEven(int i){ return i % 2 == 0; }

template<class Iterator, class UnaryF, class BinaryF>
auto processThreadContainer(Iterator beginIt, Iterator endIt, UnaryF uf, BinaryF bf) ->
//    typename std::result_of<BinaryF(typename std::result_of<UnaryF(typename std::iterator_traits<Iterator>::value_type)>::type,
//                                    typename std::result_of<UnaryF(typename std::iterator_traits<Iterator>::value_type)>::type)>::type
//    typename std::result_of<UnaryF(typename std::iterator_traits<Iterator>::value_type)>::type
    decltype (uf(std::declval<*beginIt>()))
{
    //std::cout << *beginIt << ", " << *std::prev(endIt) << '\n';
    using RetType = decltype (uf(std::declval<*beginIt>()));
//    using RetType = typename std::result_of<UnaryF(typename std::iterator_traits<Iterator>::value_type)>::type;
    RetType result{uf(*beginIt)};
    while (++beginIt != endIt)
    {
        result = bf(result, uf(*beginIt));
    }
    return result;
}

template<class Iterator, class UnaryF, class BinaryF>
auto map_reduce(Iterator p, Iterator q, UnaryF f1, BinaryF f2, size_t num) ->
//    typename std::result_of<BinaryF(typename std::result_of<UnaryF(typename std::iterator_traits<Iterator>::value_type)>::type,
//                                    typename std::result_of<UnaryF(typename std::iterator_traits<Iterator>::value_type)>::type)>::type
//    typename std::result_of<UnaryF(typename std::iterator_traits<Iterator>::value_type)>::type
    decltype (f1(typename std::declval<*p>()))
{
    size_t containerSize = std::distance(p, q);
//    std::cout << "Init container size " << containerSize << "\n";
    if (containerSize > 0)
    {
        bool divides = containerSize % num;
        size_t elemsPerThread = divides ? containerSize / num : containerSize / num + 1;
//        std::cout << "Elements per thread " << elemsPerThread << '\n';
        using ElemType = typename std::iterator_traits<Iterator>::value_type;
        std::list<ElemType> threadContainer;
        std::vector<std::list<ElemType>> threadContainers;
        for (int iThread = 0; iThread < num; ++iThread)
        {
            threadContainers.push_back(threadContainer);
        }

        Iterator boundIt = p;
        size_t elemCounter = 0;
        size_t containerCounter = 0;
        while (elemCounter < containerSize - containerSize % num)
        {
            threadContainers[containerCounter].push_back(*boundIt);
            if (threadContainers[containerCounter].size() == elemsPerThread)
            {
                ++containerCounter;
            }
            ++elemCounter;
            ++boundIt;
        }

        if (divides)
        {
            while (boundIt != q)
            {
                threadContainers.back().push_back(*boundIt);
                ++boundIt;
            }
        }
//        std::cout << "Containers " << threadContainers.size() << ", threads " << num << '\n';

        using RetType = decltype (f1(std::declval<*p>()));
        std::future<RetType> fut = std::async(/*std::launch::async, */
                                              //static_cast<RetType(*)(Iterator, UnaryF, BinaryF)>(&processThreadContainer/*<Iterator, UnaryF, BinaryF>*/),
                                              processThreadContainer<decltype (threadContainers[0].begin()), decltype (f1), decltype (f2)>,
                                              threadContainers[0].begin(), threadContainers[0].end(), f1, f2);
        RetType result{fut.get()};
//        std::vector<RetType> results = {fut.get()};

//        std::future<RetType> fut;
//        std::vector<RetType> results;
        for (size_t iTc = 1; iTc < threadContainers.size(); ++iTc)
        {
            fut = std::async(/*std::launch::async, */
                             //static_cast<RetType(*)(Iterator, UnaryF, BinaryF)>(&processThreadContainer/*<Iterator, UnaryF, BinaryF>*/),
                             processThreadContainer<decltype (threadContainers[iTc].begin()), decltype (f1), decltype (f2)>,
                             threadContainers[iTc].begin(), threadContainers[iTc].end(), f1, f2);
            result = f2(result, fut.get());
//            results.push_back(RetType{fut.get()});
        }


//        return std::accumulate(++results.begin(), results.end(), results[0], f2);
        return result;
    }

//    return result;
}

int main()
{
//    std::list<int> l = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
//    auto sum = map_reduce(l.begin(), l.end(), [](int i){ return i; }/*getElement*/, std::plus<int>()/*plus<int>*/, 3);
//    std::cout << '\n' << sum << '\n';

//    // проверка наличия чётных чисел в четыре потока
//    auto has_even = map_reduce(l.begin(), l.end(), [](int i){ return i % 2 == 0; }, std::logical_or<bool>(), 4);
//    std::cout << '\n' << has_even << '\n';

//    std::list<std::string> l = {"4", "1", "2", "3", "5", "11", "6", "7", "8", "9", "10"};
    std::list<CustomEl<std::string>> l;
    l.push_back(CustomEl<std::string>{"4"});
    l.push_back(CustomEl<std::string>{"1"});
//    std::list<char> l = {'4', '1', '2', '3', '5', '0', '6', '7', '8', '9', '0'};
    for (auto i = 1; i < l.size(); ++i)
    {
//        auto sum = map_reduce(l.cbegin(), l.cend(), [](char i){ return i; }, std::plus<char>(), i);
        auto sum = map_reduce(l.cbegin(), l.cend(), [](CustomEl<std::string> i){ return i.val_.size(); }, std::plus<size_t>(), i);
        std::cout << '\n' << sum << '\n';
    }

    return 0;
}
