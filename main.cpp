#include "HashMap.h"

#include <algorithm>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

void printList(const List<int>& numbers) {
    for (auto it = numbers.cbegin(); it != numbers.cend(); ++it)
        std::cout << *it << ' ';
    std::cout << '\n';
}

void demoList() {
    std::cout << "1. Список и двунаправленные итераторы\n";
    List<int> numbers{2, 4};
    numbers.push_front(1);
    numbers.push_back(5);
    std::cout << "После добавления в начало и конец: ";
    printList(numbers);

    auto four = std::find(numbers.begin(), numbers.end(), 4);
    numbers.insert(four, 3);
    std::cout << "Вставили 3 перед найденной 4: ";
    printList(numbers);

    std::cout << "Обход от конца к началу: ";
    for (auto it = numbers.end(); it != numbers.begin(); )
        std::cout << *--it << ' ';
    std::cout << '\n';

    for (auto it = numbers.begin(); it != numbers.end(); ++it)
        *it *= 10;
    std::cout << "Умножили элементы через итератор на 10: ";
    printList(numbers);

    numbers.erase(four);
    std::reverse(numbers.begin(), numbers.end());
    std::cout << "Удалили 40 и применили std::reverse: ";
    printList(numbers);
}

void demoHashMap() {
    std::cout << "\n2. Хеш-таблица и обход пар ключ-значение\n";
    HashMap<std::string, int> scores(2);
    scores.insert("Анна", 80);
    scores["Иван"] = 70;
    auto [anna, inserted] = scores.insert("Анна", 100);
    std::cout << "Повторная вставка ключа Анна: "
              << (inserted ? "добавлен" : "отклонена")
              << ", баллы: " << anna->second << '\n';

    const auto before = scores.bucket_count();
    scores["Олег"] = 90;
    std::cout << "После третьей вставки бакетов: " << before
              << " -> " << scores.bucket_count()
              << ", коэффициент заполнения: " << scores.load_factor() << '\n';

    auto ivan = scores.find("Иван");
    if (ivan != scores.end()) {
        ivan->second += 5;
        std::cout << "Добавили Ивану 5 баллов через find: " << scores.at("Иван") << '\n';
    }
    std::cout << "Все записи после рехеширования:\n";
    for (const auto& [name, points] : scores)
        std::cout << "  " << name << " — " << points << '\n';
}

void demoCollisions() {
    std::cout << "\n3. Коллизии в одном бакете\n";
    HashMap<int, std::string> words(1);
    words.max_load_factor(3.0f);
    words[1] = "один";
    words[2] = "два";
    words[3] = "три";
    std::cout << "Бакетов: " << words.bucket_count() << ", записей: " << words.size() << '\n';
    words.erase(2);
    std::cout << "Удалили ключ 2. Остались записи:\n";
    for (auto it = words.cbegin(); it != words.cend(); ++it)
        std::cout << "  " << it->first << " -> " << it->second << '\n';
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    demoList();
    demoHashMap();
    demoCollisions();
}
