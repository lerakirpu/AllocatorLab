#include <iostream>
#include <map>
#include <memory>
#include "my_allocator.h"
#include "my_container.h"
#include "version.h.in"

int factorial(int n) {
    int result = 1;
    for (int i = 2; i <= n; ++i) result *= i;
    return result;
}

int main() {
    std::cout << PROJECT_NAME << " " << PROJECT_VERSION << "\n\n";

    try {
        // 1) std::map<int,int>
        std::map<int, int> map1;
        // 2) заполнение 10 элементами
        for (int i = 0; i < 10; ++i) map1[i] = factorial(i);

        // 3) std::map с новым аллокатором, ограниченным 10 элементами
        using MapAlloc = my_allocator<std::pair<const int, int>, 10>;
        std::map<int, int, std::less<int>, MapAlloc> map2;
        // 4) заполнение 10 элементами
        for (int i = 0; i < 10; ++i) map2[i] = factorial(i);

        // 5) вывод всех значений
        std::cout << "std::map со стандартным аллокатором:\n";
        for (const auto& [k, v] : map1) std::cout << k << " " << v << "\n";

        std::cout << "\nstd::map с my_allocator<...,10>:\n";
        for (const auto& [k, v] : map2) std::cout << k << " " << v << "\n";

        // 6) свой контейнер для int
        my_container<int> cont1;
        // 7) заполнение 10 элементами
        for (int i = 0; i < 10; ++i) cont1.push_back(i);

        // 8) свой контейнер с новым аллокатором, ограниченным 10 элементами
        my_container<int, my_allocator<int, 10>> cont2;
        // 9) заполнение 10 элементами
        for (int i = 0; i < 10; ++i) cont2.push_back(i);

        // 10) вывод всех значений
        std::cout << "\nmy_container со std::allocator:\n";
        bool first = true;
        for (int v : cont1) { if (!first) std::cout << " "; std::cout << v; first = false; }
        std::cout << "\n";

        std::cout << "\nmy_container с my_allocator<int,10>:\n";
        first = true;
        for (int v : cont2) { if (!first) std::cout << " "; std::cout << v; first = false; }
        std::cout << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}