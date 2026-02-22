#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdlib>

using namespace std;

const int MAX_ITEMS = 50;

struct Product {
    string name;
    double price;
};

Product priceList[MAX_ITEMS];
int productCount = 0;

string toLower(string s) {
    string result;
    for (int i = 0; i < (int)s.size(); ) {
        unsigned char c = s[i];
        if (c < 128) {
            if (c >= 'A' && c <= 'Z') c += 32;
            result += (char)c;
            i++;
        }
        else if ((c & 0xE0) == 0xC0 && i + 1 < (int)s.size()) {
            unsigned char c2 = s[i + 1];
            unsigned int code = ((c & 0x1F) << 6) | (c2 & 0x3F);
            if (code >= 0x410 && code <= 0x42F) code += 0x20;
            if (code == 0x401) code = 0x451;
            result += (char)(0xC0 | (code >> 6));
            result += (char)(0x80 | (code & 0x3F));
            i += 2;
        }
        else {
            result += s[i];
            i++;
        }
    }
    return result;
}

string trim(string s) {
    int a = 0, b = s.size() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t')) b--;
    if (a > b) return "";
    return s.substr(a, b - a + 1);
}

bool startsWith(const string& str, const string& prefix) {
    if (prefix.size() > str.size()) return false;
    for (int i = 0; i < (int)prefix.size(); i++)
        if (str[i] != prefix[i]) return false;
    return true;
}

void createDefaultPriceList(const string& fname) {
    ofstream f(fname.c_str());
    f << "Картошка - 16" << endl;
    f << "Сахар - 20" << endl;
    f << "Мука - 12" << endl;
    f << "Рис - 25" << endl;
    f << "Молоко - 30" << endl;
    f << "Масло - 45" << endl;
    f.close();
    cout << "[Сервер] Создан прайс-лист: " << fname << endl;
}

void loadPriceList(const string& fname) {
    ifstream f(fname.c_str());
    if (!f.is_open()) {
        createDefaultPriceList(fname);
        f.open(fname.c_str());
    }
    string line;
    while (getline(f, line)) {
        line = trim(line);
        if (line.empty()) continue;

        int sep = line.find(" - ");
        int sepLen = 3;
        if (sep == (int)string::npos) {
            sep = line.find(" — ");
            sepLen = strlen(" — ");
        }
        if (sep == (int)string::npos) continue;

        string name = trim(line.substr(0, sep));
        string priceStr = trim(line.substr(sep + sepLen));

        int g = priceStr.find("грн");
        if (g != (int)string::npos)
            priceStr = trim(priceStr.substr(0, g));

        priceList[productCount].name = toLower(name);
        priceList[productCount].price = atof(priceStr.c_str());
        productCount++;
    }
    f.close();
}

int commonPrefix(const string& a, const string& b) {
    int len = a.size();
    if ((int)b.size() < len) len = b.size();
    for (int i = 0; i < len; i++)
        if (a[i] != b[i]) return i;
    return len;
}

int findProduct(const string& word) {
    string lw = toLower(word);
    for (int i = 0; i < productCount; i++)
        if (priceList[i].name == lw) return i;
    int bestIdx = -1, bestLen = 0;
    for (int i = 0; i < productCount; i++) {
        int cp = commonPrefix(lw, priceList[i].name);
        if (cp >= 6 && cp > bestLen) {
            bestLen = cp;
            bestIdx = i;
        }
    }
    return bestIdx;
}

string nextWord(const string& s, int& pos) {
    while (pos < (int)s.size() && (s[pos] == ' ' || s[pos] == ','
        || s[pos] == '.' || s[pos] == '?' || s[pos] == '!'))
        pos++;
    int start = pos;
    while (pos < (int)s.size() && s[pos] != ' ' && s[pos] != ','
        && s[pos] != '.' && s[pos] != '?' && s[pos] != '!')
        pos++;
    if (start == pos) return "";
    return s.substr(start, pos - start);
}

void processRequest(const string& request) {
    string lower = toLower(request);
    string kg = toLower("кг");
    string i_str = toLower("и");

    string names[20];
    double quantities[20];
    double prices[20];
    int orderCount = 0;

    int pos = 0;
    while (pos < (int)lower.size()) {
        string word = nextWord(lower, pos);
        if (word.empty()) break;

        char* endp;
        double qty = strtod(word.c_str(), &endp);
        if (endp == word.c_str() || qty <= 0) continue;

        int peek = pos;
        string nxt = nextWord(lower, peek);
        if (nxt == kg) pos = peek;

        peek = pos;
        nxt = nextWord(lower, peek);
        while (nxt == i_str || nxt == toLower("а")) {
            pos = peek;
            peek = pos;
            nxt = nextWord(lower, peek);
        }

        string prodWord = nextWord(lower, pos);
        if (prodWord.empty()) break;

        int idx = findProduct(prodWord);
        if (idx != -1 && orderCount < 20) {
            names[orderCount] = priceList[idx].name;
            quantities[orderCount] = qty;
            prices[orderCount] = priceList[idx].price;
            orderCount++;
        }
    }

    if (orderCount == 0) {
        cout << "[Сервер] Не распознал товары." << endl;
        cout << "[Сервер] Пример: \"2 кг картошки и 1 кг сахара\"" << endl;
        return;
    }

    double total = 0;
    cout << endl << "[Сервер] Расчет заказа:" << endl;
    cout << "----------------------------" << endl;
    for (int i = 0; i < orderCount; i++) {
        double cost = quantities[i] * prices[i];
        total += cost;
        cout << "  " << names[i] << ": "
            << quantities[i] << " кг x " << prices[i] << " грн = "
            << cost << " грн" << endl;
    }
    cout << "----------------------------" << endl;
    cout << "  ИТОГО: " << total << " грн" << endl;
}

int main() {
    string filename = "pricelist.txt";

    cout << "========================================" << endl;
    cout << "       СЕРВЕР РАСЧЕТА ЗАКАЗОВ" << endl;
    cout << "========================================" << endl;

    loadPriceList(filename);

    if (productCount == 0) {
        cout << "[Сервер] Прайс-лист пуст!" << endl;
        return 1;
    }

    cout << endl << "[Сервер] Прайс-лист:" << endl;
    for (int i = 0; i < productCount; i++)
        cout << "  " << priceList[i].name << " - "
        << priceList[i].price << " грн/кг" << endl;

    cout << endl << "[Сервер] Жду запросы (\"выход\" - выйти)" << endl << endl;

    string request;
    while (true) {
        cout << "Клиент> ";
        getline(cin, request);
        if (request.empty()) continue;
        if (toLower(request) == toLower("выход") || request == "exit") {
            cout << "[Сервер] Завершение работы." << endl;
            break;
        }
        processRequest(request);
        cout << endl;
    }
    return 0;
}