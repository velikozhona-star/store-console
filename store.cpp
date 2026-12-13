// Магазин Gucci. Каталог, учёт товара и покупки.
#include <climits>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <windows.h>

using namespace std;

const string CATEGORIES_FILE = "categories.txt";
const string PRODUCTS_FILE = "products.txt";
const string TEMP_PRODUCTS_FILE = "products.tmp";
const string CUSTOMERS_FILE = "customers.txt";
const string PURCHASES_FILE = "purchases.txt";

// Товар одного цвета и размера со своей ценой и остатком на складе.
struct Product {
    int category;   // номер строки в файле категорий
    string name;
    string color;
    string size;
    int price;      // рубли
    int stock;      // штуки
};

// Покупатель, на имя которого оформляется покупка.
struct Customer {
    string name;
    string email;
};

// Ввод и каталог

// Читает число из отдельной строки, чтобы потом можно было ввести имя с пробелами.
int readNumber(const string& prompt) {
    cout << prompt;
    string line;
    getline(cin, line);
    istringstream input(line);
    int number;
    if (input >> number) {
        return number;
    }
    return -1;
}

// Загружает категории и товары из файлов. Поля товара разделены табуляцией.
bool loadCatalog(vector<string>& categories, vector<Product>& products) {
    ifstream categoryFile(CATEGORIES_FILE);
    ifstream productFile(PRODUCTS_FILE);
    string line;

    while (getline(categoryFile, line)) {
        categories.push_back(line);
    }
    while (getline(productFile, line)) {
        istringstream row(line);
        Product product;
        row >> product.category;
        getline(row >> ws, product.name, '\t');
        getline(row, product.color, '\t');
        getline(row, product.size, '\t');
        if (!(row >> product.price >> product.stock)) {
            return false;
        }
        if (product.price <= 0 || product.stock < 0) {
            return false;
        }
        if (product.category < 1 || product.category > static_cast<int>(categories.size())) {
            return false;
        }
        products.push_back(product);
    }
    return !categoryFile.bad() && !productFile.bad() && !products.empty();
}

// Записывает товары в прежнем порядке, чтобы их номера сохранились.
bool saveProducts(const vector<Product>& products) {
    ofstream file(TEMP_PRODUCTS_FILE);
    for (const Product& p : products) {
        file << p.category << '\t' << p.name << '\t' << p.color << '\t'
             << p.size << '\t' << p.price << '\t' << p.stock << '\n';
    }
    file.close();
    if (!file) {
        return false;
    }
    // Заменяем каталог только после записи всех строк.
    error_code error;
    filesystem::rename(TEMP_PRODUCTS_FILE, PRODUCTS_FILE, error);
    return !error;
}

// Показывает номер, описание, цену и остаток каждого товара.
void showCatalog(const vector<string>& categories, const vector<Product>& products) {
    cout << "\nКаталог и остатки\n";
    for (size_t i = 0; i < products.size(); i++) {
        const Product& p = products[i];
        cout << i + 1 << ". " << categories[p.category - 1] << " | " << p.name
             << ", " << p.color << ", " << p.size << " | " << p.price
             << " руб. | " << p.stock << " шт.\n";
    }
}

// Переводит номер товара из меню в индекс вектора. При ошибке возвращает -1.
int chooseProduct(const vector<Product>& products) {
    int number = readNumber("Номер товара: ");
    if (number < 1 || number > static_cast<int>(products.size())) {
        cout << "Выберите товар из каталога.\n";
        return -1;
    }
    return number - 1;
}

// При приходе прибавляет количество к остатку, при списании вычитает.
void changeStock(vector<Product>& products, bool incoming) {
    int index = chooseProduct(products);
    if (index < 0) {
        return;
    }
    int quantity = readNumber("Количество: ");
    if (quantity <= 0) {
        cout << "Количество должно быть больше нуля.\n";
        return;
    }
    Product& product = products[index];
    if (incoming && quantity > INT_MAX - product.stock) {
        cout << "Слишком большое количество.\n";
        return;
    }
    if (!incoming && quantity > product.stock) {
        cout << "Недостаточно товара на складе.\n";
        return;
    }

    int oldStock = product.stock;
    if (incoming) {
        product.stock += quantity;
    } else {
        product.stock -= quantity;
    }
    if (!saveProducts(products)) {
        product.stock = oldStock;
        cout << "Не удалось сохранить остатки в " << PRODUCTS_FILE << ".\n";
        return;
    }
    cout << "Остаток: " << product.stock << " шт.\n";
}

// Покупатели

// Читает список покупателей. При первом запуске он пуст.
void loadCustomers(vector<Customer>& customers) {
    ifstream file(CUSTOMERS_FILE);
    string line;
    while (getline(file, line)) {
        istringstream row(line);
        Customer customer;
        getline(row, customer.name, '\t');
        if (getline(row, customer.email)) {
            customers.push_back(customer);
        }
    }
}

// Показывает покупателей с номерами, по которым их выбирают при покупке.
void showCustomers(const vector<Customer>& customers) {
    if (customers.empty()) {
        cout << "Покупателей пока нет.\n";
    }
    for (size_t i = 0; i < customers.size(); i++) {
        cout << i + 1 << ". " << customers[i].name << " — " << customers[i].email << '\n';
    }
}

// Спрашивает имя и почту, дописывает покупателя в файл и в список.
bool addCustomer(vector<Customer>& customers) {
    Customer customer;
    cout << "Имя: ";
    getline(cin, customer.name);
    cout << "Почта: ";
    getline(cin, customer.email);
    if (customer.name.empty() || customer.email.empty()) {
        cout << "Введите имя и почту.\n";
        return false;
    }

    ofstream file(CUSTOMERS_FILE, ios::app);
    file << customer.name << '\t' << customer.email << '\n';
    file.close();
    if (!file) {
        cout << "Не удалось записать покупателя в " << CUSTOMERS_FILE << ".\n";
        return false;
    }
    customers.push_back(customer);
    cout << "Добавлен покупатель №" << customers.size() << ".\n";
    return true;
}

// Покупка

// Собирает строки чека для экрана и файла. Пустой корзине соответствует пустая строка.
string cartText(const vector<Product>& products, const vector<int>& cart) {
    ostringstream text;
    long long total = 0;
    for (size_t i = 0; i < cart.size(); i++) {
        if (cart[i] == 0) {
            continue;
        }
        const Product& p = products[i];
        long long sum = 1LL * p.price * cart[i];
        text << i + 1 << ". " << p.name << ", " << p.color << ", " << p.size
             << " — " << cart[i] << " шт. x " << p.price << " руб. = " << sum << " руб.\n";
        total += sum;
    }
    if (text.str().empty()) {
        return "";
    }
    text << "Итого: " << total << " руб.\n";
    return text.str();
}

// Добавляет в корзину или убирает из неё указанное количество товара.
void changeCart(const vector<Product>& products, vector<int>& cart, bool adding) {
    int index = chooseProduct(products);
    if (index < 0) {
        return;
    }
    int quantity = readNumber("Количество: ");
    if (quantity <= 0) {
        cout << "Количество должно быть больше нуля.\n";
        return;
    }
    if (adding) {
        if (quantity > products[index].stock - cart[index]) {
            cout << "Недостаточно товара на складе.\n";
            return;
        }
        cart[index] += quantity;
    } else {
        if (quantity > cart[index]) {
            cout << "В корзине меньше единиц этого товара.\n";
            return;
        }
        cart[index] -= quantity;
    }
}

// Списывает проданные товары и дописывает чек в историю покупок.
bool checkout(vector<Product>& products, const vector<int>& cart, const string& receipt) {
    ofstream history(PURCHASES_FILE, ios::app);
    if (!history) {
        cout << "Не удалось открыть " << PURCHASES_FILE << ".\n";
        return false;
    }

    // Сохраняем прежние остатки в products, пока не записаны и каталог, и чек.
    vector<Product> remaining = products;
    for (size_t i = 0; i < cart.size(); i++) {
        remaining[i].stock -= cart[i];
    }
    if (!saveProducts(remaining)) {
        cout << "Не удалось сохранить остатки в " << PRODUCTS_FILE << ".\n";
        return false;
    }
    history << receipt << '\n';
    history.close();
    if (!history) {
        cout << "Не удалось сохранить чек.\n";
        if (!saveProducts(products)) {
            cout << "Не удалось восстановить остатки в " << PRODUCTS_FILE << ".\n";
        }
        return false;
    }
    products = remaining;
    cout << receipt;
    return true;
}

// Выбирает покупателя и даёт собрать, оформить или отменить его заказ.
void purchase(const vector<string>& categories, vector<Product>& products, vector<Customer>& customers) {
    showCustomers(customers);
    int number = readNumber("Номер покупателя (0 — добавить нового): ");
    if (number == 0) {
        if (!addCustomer(customers)) {
            return;
        }
        number = static_cast<int>(customers.size());
    }
    if (number < 1 || number > static_cast<int>(customers.size())) {
        cout << "Выберите покупателя из списка.\n";
        return;
    }

    showCatalog(categories, products);
    // cart[i] хранит количество товара products[i]. Остаток меняется при оформлении.
    vector<int> cart(products.size(), 0);
    while (cin) {
        string items = cartText(products, cart);
        if (items.empty()) {
            cout << "\nКорзина пуста.\n";
        } else {
            cout << "\nКорзина\n" << items;
        }
        cout << "1. Добавить товар\n2. Убрать товар\n3. Оформить покупку\n0. Отмена\n";
        int choice = readNumber("Ваш выбор: ");
        if (choice == 0) {
            return;
        } else if (choice == 1 || choice == 2) {
            changeCart(products, cart, choice == 1);
        } else if (choice == 3) {
            if (items.empty()) {
                cout << "Сначала добавьте товар.\n";
            } else {
                string receipt = "Покупатель: " + customers[number - 1].name + "\n" + items;
                if (checkout(products, cart, receipt)) {
                    return;
                }
            }
        } else {
            cout << "Выберите пункт меню.\n";
        }
    }
}

// Запуск программы и главное меню

// Загружает файлы магазина и выполняет выбранную операцию.
int main() {
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    vector<string> categories;
    vector<Product> products;
    vector<Customer> customers;
    if (!loadCatalog(categories, products)) {
        cout << "Не удалось прочитать каталог. Проверьте " << CATEGORIES_FILE << " и " << PRODUCTS_FILE << ".\n";
        return 1;
    }
    loadCustomers(customers);

    while (cin) {
        cout << "\nМагазин Gucci\n"
             << "1. Каталог и остатки\n2. Приход\n3. Списание\n"
             << "4. Покупатели\n5. Покупка\n0. Выход\n";
        int choice = readNumber("Ваш выбор: ");
        if (choice == 0) {
            break;
        } else if (choice == 1) {
            showCatalog(categories, products);
        } else if (choice == 2 || choice == 3) {
            showCatalog(categories, products);
            changeStock(products, choice == 2);
        } else if (choice == 4) {
            showCustomers(customers);
            int action = readNumber("1 — добавить покупателя, 0 — назад: ");
            if (action == 1) {
                addCustomer(customers);
            }
        } else if (choice == 5) {
            purchase(categories, products, customers);
        } else {
            cout << "Выберите пункт меню.\n";
        }
    }
    return 0;
}
