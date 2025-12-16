#include "include/QaS.h"

int main() {
    std::cout << "=== Демонстрация контейнера c int ===\n";

    CustomMemoryResource mem;

    std::pmr::polymorphic_allocator<int> intAlloc(&mem);
    Queue<int, std::pmr::polymorphic_allocator<int>> qtest(intAlloc);
    int task = 0;
    do {
        std::cout << "Введите команду: \n" <<
            "1 - Добавление int\n" <<  
            "2 - Удаление эллемента,\n" << 
            "3 - Вывод первого эллемента,\n" << 
            "0 - Выход из функции,\n";
        std::cin >> task;
        if (task == 1) {
            int a;
            std::cout << "Введите int: ";
            std::cin >> a;
            qtest.push(a);
        }
        else if (task == 2) {
            qtest.pop();
        }
        else if (task == 3) {
            std::cout << qtest.front()  << std::endl;
        }
        else if (task > 3) {
            std::cout << "Неверная комманда\n";
        }
    } while(task != 0);

    std::cout << "=== Демонстрация контейнера co struct ===\n";
    std::pmr::polymorphic_allocator<random_struct> rs_Alloc(&mem);
    Queue<random_struct, std::pmr::polymorphic_allocator<random_struct>> qtest_struct(rs_Alloc);
    do {
        std::cout << "Введите команду: \n" <<
            "1 - Добавление struct, содержащую int, double, char[16]\n" <<  
            "2 - Удаление эллемента,\n" << 
            "3 - Вывод первого эллемента,\n" << 
            "0 - Выход из функции,\n";
        std::cin >> task;
        if (task == 1) {
            int a;
            double b;
            char c[16];
            std::cout << "Введите int: ";
            std::cin >> a;
            std::cout << "Введите double: ";
            std::cin >> b;
            std::cout << "Введите char[16]: ";
            std::cin >> c;
            qtest_struct.push(random_struct(a, b, c));
        }
        else if (task == 2) {
            qtest_struct.pop();
        }
        else if (task == 3) {
            std::cout << qtest_struct.front() << std::endl;
        }
        else if (task > 3) {
            std::cout << "Неверная комманда\n";
        }
    } while(task != 0);
    std::cout << "=== конец демонстрации ===\n";
    return 0;
}