#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <limits>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <cmath>    // для isfinite
#include <clocale>  // для setlocale

#define NOMINMAX
#include <windows.h>

using namespace std;

// ======================== Интерфейс стратегии скидки ========================

class IDiscountStrategy {
public:
    virtual ~IDiscountStrategy() = default;
    // apply – расчет итоговой цены по базовой
    virtual double apply(double basePrice) const = 0;
};

// ======================== Конкретные стратегии ========================

// Без скидки
class NoDiscountStrategy : public IDiscountStrategy {
public:
    double apply(double basePrice) const override {
        return basePrice;
    }
};

// Скидка в процентах
class PercentDiscountStrategy : public IDiscountStrategy {
private:
    double percent; // 0–100

public:
    explicit PercentDiscountStrategy(double percent)
        : percent(percent) {
        if (percent < 0.0 || percent > 100.0) {
            throw invalid_argument("Скидка должна быть в диапазоне 0–100 процентов");
        }
    }

    double apply(double basePrice) const override {
        double discountValue = basePrice * (percent / 100.0);
        return basePrice - discountValue;
    }
};

// ======================== Класс товара ========================

class Product {
private:
    string name;
    double basePrice;
    shared_ptr<IDiscountStrategy> discount;

public:
    Product(const string& name,
        double basePrice,
        shared_ptr<IDiscountStrategy> discount)
        : name(name),
        basePrice(basePrice),
        discount(std::move(discount)) {

        if (name.empty()) {
            throw invalid_argument("Название товара не может быть пустым");
        }

        const double MAX_PRICE = 10'000'000.0;
        if (!isfinite(basePrice) || basePrice <= 0.0 || basePrice > MAX_PRICE) {
            throw invalid_argument("Цена должна быть в диапазоне 1–10 000 000");
        }

        if (!this->discount) {
            throw invalid_argument("Стратегия скидки не задана");
        }
    }

    const string& getName() const {
        return name;
    }

    double getBasePrice() const {
        return basePrice;
    }

    double getFinalPrice() const {
        return discount->apply(basePrice);
    }
};

// ======================== Класс магазина ========================

class Shop {
private:
    vector<Product> products;

public:
    void addProduct(const string& name, double price) {
        auto strategy = make_shared<NoDiscountStrategy>();
        products.emplace_back(name, price, strategy);
        cout << "Товар добавлен. Сейчас в магазине товаров: "
            << products.size() << "\n";
    }

    void addDiscountedProduct(const string& name, double price, double percentDiscount) {
        auto strategy = make_shared<PercentDiscountStrategy>(percentDiscount);
        products.emplace_back(name, price, strategy);
        cout << "Товар добавлен. Сейчас в магазине товаров: "
            << products.size() << "\n";
    }

    void printAllProducts() const {
        if (products.empty()) {
            cout << "Список товаров пуст." << endl;
            return;
        }

        cout << "\nТовары в магазине:" << endl;
        cout << left << setw(3) << "№"
            << setw(25) << "Название"
            << setw(15) << "Базовая цена"
            << setw(15) << "Итоговая цена" << endl;
        cout << string(58, '-') << endl;

        for (size_t i = 0; i < products.size(); ++i) {
            const auto& p = products[i];
            cout << left << setw(3) << (i + 1)
                << setw(25) << p.getName()
                << setw(15) << p.getBasePrice()
                << setw(15) << p.getFinalPrice()
                << endl;
        }
        cout << endl;
    }

    const Product& findCheapestProduct() const {
        if (products.empty()) {
            throw runtime_error("Список товаров пуст – нечего искать");
        }

        size_t minIndex = 0;
        double minPrice = products[0].getFinalPrice();

        for (size_t i = 1; i < products.size(); ++i) {
            double currentPrice = products[i].getFinalPrice();
            if (currentPrice < minPrice) {
                minPrice = currentPrice;
                minIndex = i;
            }
        }

        return products[minIndex];
    }
};

// ======================== Вспомогательные функции ========================

// Обрезка пробелов по краям строки
string trim(const string& s) {
    size_t start = 0;
    while (start < s.size() && isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

// Чтение строки с приглашением
string inputLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        throw runtime_error("Ввод неожиданно завершен");
    }
    return line;
}

// Строгий ввод int: вся строка должна быть целым числом без мусора
int inputInt(const string& prompt, int minVal, int maxVal) {
    while (true) {
        string line = trim(inputLine(prompt));
        if (line.empty()) {
            cout << "Ошибка: строка пуста. Повторите ввод.\n";
            continue;
        }
        try {
            size_t pos = 0;
            long long value = stoll(line, &pos);

            if (pos != line.size()) {
                cout << "Ошибка: введите целое число. Повторите ввод.\n";
                continue;
            }
            if (value < minVal || value > maxVal) {
                cout << "Значение должно быть в диапазоне ["
                    << minVal << "; " << maxVal << "]. Повторите ввод.\n";
                continue;
            }
            return static_cast<int>(value);
        }
        catch (const invalid_argument&) {
            cout << "Ошибка: введите целое число. Повторите ввод.\n";
        }
        catch (const out_of_range&) {
            cout << "Ошибка: число слишком большое. Повторите ввод.\n";
        }
    }
}

// Строгий ввод double: вся строка должна быть числом без мусора
double inputDouble(const string& prompt, double minVal, double maxVal) {
    while (true) {
        string line = trim(inputLine(prompt));
        if (line.empty()) {
            cout << "Ошибка: строка пуста. Повторите ввод.\n";
            continue;
        }
        try {
            size_t pos = 0;
            double value = stod(line, &pos);

            if (pos != line.size()) {
                cout << "Ошибка: после числа не должно быть символов. Повторите ввод.\n";
                continue;
            }
            if (!isfinite(value)) {
                cout << "Ошибка: недопустимое число. Повторите ввод.\n";
                continue;
            }
            if (value < minVal || value > maxVal) {
                cout << "Значение должно быть в диапазоне ["
                    << minVal << "; " << maxVal << "]. Повторите ввод.\n";
                continue;
            }
            return value;
        }
        catch (const invalid_argument&) {
            cout << "Ошибка: введите число. Повторите ввод.\n";
        }
        catch (const out_of_range&) {
            cout << "Ошибка: число слишком большое по модулю. Повторите ввод.\n";
        }
    }
}

// Ввод непустой строки (название товара)
string inputNonEmptyString(const string& prompt) {
    while (true) {
        string s = trim(inputLine(prompt));
        if (s.empty()) {
            cout << "Строка не может быть пустой. Повторите ввод.\n";
            continue;
        }
        return s;
    }
}

// ======================== main ========================

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, "Russian");

    Shop shop;

    try {
        while (true) {
            cout << "================ Интернет-магазин ================" << endl;
            cout << "1 – Добавить товар без скидки" << endl;
            cout << "2 – Добавить товар со скидкой" << endl;
            cout << "3 – Показать все товары" << endl;
            cout << "4 – Найти товар с минимальной ценой" << endl;
            cout << "0 – Выход" << endl;

            int choice = inputInt("Выберите пункт меню: ", 0, 4);
            cout << endl;

            try {
                if (choice == 0) {
                    cout << "Выход из программы." << endl;
                    break;
                }
                else if (choice == 1) {
                    string name = inputNonEmptyString("Введите название товара: ");
                    double price = inputDouble("Введите цену (1–10 000 000): ",
                        1.0, 10'000'000.0);
                    shop.addProduct(name, price);
                    cout << "Товар без скидки добавлен.\n\n";
                }
                else if (choice == 2) {
                    string name = inputNonEmptyString("Введите название товара: ");
                    double price = inputDouble("Введите цену (1–10 000 000): ",
                        1.0, 10'000'000.0);
                    double percent = inputDouble("Введите скидку (0–100%): ",
                        0.0, 100.0);
                    shop.addDiscountedProduct(name, price, percent);
                    cout << "Товар со скидкой добавлен.\n\n";
                }
                else if (choice == 3) {
                    shop.printAllProducts();
                }
                else if (choice == 4) {
                    const Product& p = shop.findCheapestProduct();
                    cout << "Минимальная итоговая цена:" << endl;
                    cout << "Название: " << p.getName() << endl;
                    cout << "Базовая цена: " << p.getBasePrice() << endl;
                    cout << "Итоговая цена: " << p.getFinalPrice() << endl << endl;
                }
            }
            catch (const exception& e) {
                cout << "Ошибка: " << e.what() << "\n\n";
            }
        }
    }
    catch (const exception& e) {
        cout << "Критическая ошибка: " << e.what() << endl;
    }

    return 0;
}
