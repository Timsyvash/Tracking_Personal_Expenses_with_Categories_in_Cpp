#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <limits>
#include <map>

using namespace std;

struct Expense {
  double amount;
  string category;
  string note;
};

void clearInput() {
  cin.clear();
  cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int readIntInRange(const string& prompt, int min_val, int max_val) {
  int value;
  cout << prompt;
  while (!(cin >> value) || value < min_val || value > max_val) {
    cout << "Помилка! Введіть число від " << min_val << " до " << max_val << ": ";
    clearInput();
  }
  clearInput();
  return value;
}

double readPositiveDouble(const string& prompt) {
  double value;
  cout << prompt;
  while (!(cin >> value) || value <= 0.0) {
    cout << "Помилка! Введіть додатне число (наприклад, 45.50): ";
    clearInput();
  }
  clearInput();
  return value;
}

string readNonEmptyLine(const string& prompt) {
  string line;
  cout << prompt;
  getline(cin, line);
  while (line.empty()) {
    cout << "Поле не може бути порожнім. Введіть ще раз: ";
    getline(cin, line);
  }
  return line;
}

string sanitizeField(string text) {
  for (char& ch : text) {
    if (ch == '|') {
      ch = '/';
    }
  }
  return text;
}

bool saveExpenses(const vector<Expense>& expenses, const string& filename) {
  ofstream out(filename);
  if (!out.is_open()) {
    return false;
  }

  out << fixed << setprecision(2);
  for (const Expense& exp : expenses) {
    out << exp.amount << "|"
        << sanitizeField(exp.category) << "|"
        << sanitizeField(exp.note) << "\n";
  }
  return true;
}

void loadExpenses(vector<Expense>& expenses, const string& filename) {
  expenses.clear();
  ifstream in(filename);
  if (!in.is_open()) {
    return;
  }

  string line;
  while (getline(in, line)) {
    if (line.empty()) continue;

    size_t p1 = line.find('|');
    if (p1 == string::npos) continue;
    size_t p2 = line.find('|', p1 + 1);
    if (p2 == string::npos) continue;

    string amount_str = line.substr(0, p1);
    string category = line.substr(p1 + 1, p2 - (p1 + 1));
    string note = line.substr(p2 + 1);

    if (amount_str.empty() || category.empty()) continue;

    try {
      double amount = stod(amount_str);
      if (amount > 0.0) {
        expenses.push_back({amount, category, note});
      }
    } catch (...) {
      continue;
    }
  }
}

string chooseCategory() {
  const vector<string> categories = {
      "Продукти",
      "Транспорт",
      "Кафе та їжа",
      "Комунальні / Дім",
      "Розваги",
      "Інше"
  };

  cout << "\nОберіть категорію:\n";
  for (size_t i = 0; i < categories.size(); ++i) {
    cout << (i + 1) << ". " << categories[i] << "\n";
  }
  cout << (categories.size() + 1) << ". Ввести свою категорію\n";

  int choice = readIntInRange("Ваш вибір: ", 1, static_cast<int>(categories.size()) + 1);
  if (choice <= static_cast<int>(categories.size())) {
    return categories[choice - 1];
  }
  return sanitizeField(readNonEmptyLine("Введіть назву категорії: "));
}

void addExpense(vector<Expense>& expenses, const string& filename) {
  double amount = readPositiveDouble("Введіть суму витрати: ");
  string category = chooseCategory();
  string note = sanitizeField(readNonEmptyLine("Короткий опис витрати: "));

  expenses.push_back({amount, category, note});
  if (saveExpenses(expenses, filename)) {
    cout << "Витрату додано та збережено у " << filename << "!\n";
  } else {
    cout << "Витрату додано, але не вдалося зберегти файл.\n";
  }
}

void showAllExpenses(const vector<Expense>& expenses) {
  cout << "\n=== Усі витрати ===\n";
  if (expenses.empty()) {
    cout << "Записів поки немає.\n";
    return;
  }

  double total = 0.0;
  cout << fixed << setprecision(2);
  for (size_t i = 0; i < expenses.size(); ++i) {
    cout << (i + 1) << ". " << expenses[i].amount << " | "
         << "[" << expenses[i].category << "] "
         << expenses[i].note << "\n";
    total += expenses[i].amount;
  }
  cout << "------------------------\n";
  cout << "Загальна сума: " << total << "\n";
}

void showByCategory(const vector<Expense>& expenses) {
  cout << "\n=== Витрати по категоріях ===\n";
  if (expenses.empty()) {
    cout << "Немає даних для аналізу.\n";
    return;
  }

  map<string, double> totals;
  map<string, int> counts;
  double grand_total = 0.0;

  for (const Expense& exp : expenses) {
    totals[exp.category] += exp.amount;
    counts[exp.category] += 1;
    grand_total += exp.amount;
  }

  cout << fixed << setprecision(2);
  for (const auto& pair : totals) {
    const string& cat = pair.first;
    double sum = pair.second;
    double percent = (grand_total > 0.0) ? (sum / grand_total) * 100.0 : 0.0;
    cout << "- " << cat << ": " << sum
         << " (" << counts[cat] << " шт., "
         << setprecision(1) << percent << "%)\n"
         << setprecision(2);
  }
  cout << "------------------------\n";
  cout << "Разом: " << grand_total << "\n";
}

void deleteExpense(vector<Expense>& expenses, const string& filename) {
  if (expenses.empty()) {
    cout << "Список витрат порожній, видаляти нічого.\n";
    return;
  }

  showAllExpenses(expenses);
  int idx = readIntInRange("Введіть номер витрати для видалення: ", 1, static_cast<int>(expenses.size()));
  expenses.erase(expenses.begin() + (idx - 1));
  saveExpenses(expenses, filename);
  cout << "Запис видалено та файл оновлено!\n";
}

int main() {
  const string filename = "expenses.txt";
  vector<Expense> expenses;

  loadExpenses(expenses, filename);

  cout << "=== Облік особистих витрат ===\n";
  cout << "Завантажено записів: " << expenses.size() << "\n";

  while (true) {
    cout << "\nМеню:\n";
    cout << "1. Додати витрату\n";
    cout << "2. Показати всі витрати\n";
    cout << "3. Звіт по категоріях\n";
    cout << "4. Видалити витрату\n";
    cout << "0. Вихід\n";

    int choice = readIntInRange("Ваш вибір: ", 0, 4);

    switch (choice) {
      case 1:
        addExpense(expenses, filename);
        break;
      case 2:
        showAllExpenses(expenses);
        break;
      case 3:
        showByCategory(expenses);
        break;
      case 4:
        deleteExpense(expenses, filename);
        break;
      case 0:
        saveExpenses(expenses, filename);
        cout << "Дані збережено у " << filename << ". До зустрічі!\n";
        return 0;
    }
  }
}
