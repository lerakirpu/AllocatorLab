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
        std::map<int, int> map1;
        for (int i = 0; i < 10; ++i) map1[i] = factorial(i);

        // std::map с новым аллокатором, ограниченным 10 элементами
        using MapAlloc = my_allocator<std::pair<const int, int>, 10>;
        std::map<int, int, std::less<int>, MapAlloc> map2;
        for (int i = 0; i < 10; ++i) map2[i] = factorial(i);
        std::cout << "Стандартный map:\n";

        for (const auto& [k, v] : map1) std::cout << k << " " << v << "\n";
        std::cout << "\nСтандартный map с собственным аллокатором:\n";
        for (const auto& [k, v] : map2) std::cout << k << " " << v << "\n";

        // собственный контейнер для int
        my_container<int> cont1;
        for (int i = 0; i < 10; ++i) cont1.push_back(i);

        // свой контейнер с новым аллокатором, ограниченным 10 элементами
        my_container<int, my_allocator<int, 10>> cont2;
        for (int i = 0; i < 10; ++i) cont2.push_back(i);

        // вывод всех значений
        std::cout << "\nКонтейнер со стандартный аллокатором:\n";
        bool first = true;
        for (int v : cont1) { if (!first) std::cout << " "; std::cout << v; first = false; }
        std::cout << "\n";

        std::cout << "\nКонтейнер с собственным аллокатором:\n";
        first = true;
        for (int v : cont2) { if (!first) std::cout << " "; std::cout << v; first = false; }
        std::cout << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}