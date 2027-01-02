#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include "Simulation.h"
#include "StabilityAnalyzer.h"

using namespace std;

static string trim(const string& s)
{
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static string readLine(const string& prompt)
{
    cout << prompt << ": ";
    string s;
    if (!getline(cin, s)) throw runtime_error("ввод закрыт");
    return trim(s);
}

static double readDouble(const string& prompt, double lo = -1e12, double hi = 1e12)
{
    while (true) {
        string s = readLine(prompt);
        replace(s.begin(), s.end(), ',', '.');
        try {
            size_t pos = 0;
            double v = stod(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) return v;
        } catch (...) {
        }
        // текст не число или вне диапазона: просим повторить ввод ниже
        cout << "  Некорректный ввод, повторите.\n";
    }
}

static int readInt(const string& prompt, int lo, int hi)
{
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos = 0;
            int v = stoi(s, &pos);
            if (pos == s.size() && v >= lo && v <= hi) return v;
        } catch (...) {
        }
        // текст не число или вне диапазона: просим повторить ввод ниже
        cout << "  Введите целое число от " << lo << " до " << hi << ".\n";
    }
}

static SimMode readMode()
{
    while (true) {
        string s = readLine("Режим (A - n шагов, B - до |e| <= eps)");
        if (s == "A" || s == "a" || s == "А" || s == "а") return SimMode::FixedSteps;
        if (s == "B" || s == "b" || s == "Б" || s == "б") return SimMode::UntilSettled;
        cout << "  Введите A или B.\n";
    }
}

int main(int argc, char** argv)
{
    string outPath = (argc > 1) ? argv[1] : "results/last.csv";

    try {
        SimConfig c;

        cout << "=== ПИД-регулирование объектов из ЛР №1 ===\n";
        cout << "Объекты: 1 - линейная 1.1, 2 - нелинейная 2.5, 3 - интегратор 3.9\n";
        c.plant = static_cast<PlantType>(readInt("Объект (1-3)", 1, 3));

        if (c.plant != PlantType::Integrator)
            c.a = readDouble("Коэффициент a");
        c.b = readDouble("Коэффициент b");
        c.dt = readDouble("Шаг dt (для объекта 3 это h)", 1e-9);

        c.kp = readDouble("Kp");
        c.ki = readDouble("Ki");
        c.kd = readDouble("Kd");

        c.setpoint = readDouble("Заданное значение w");
        c.y0 = readDouble("Начальное значение выхода y(0)");
        c.u0 = readDouble("Начальное значение управления u(0)");
        while (true) {
            c.uMin = readDouble("Нижний предел управления u_min");
            c.uMax = readDouble("Верхний предел управления u_max");
            if (c.uMin < c.uMax) break;
            cout << "  u_min должен быть меньше u_max.\n";
        }

        c.mode = readMode();
        c.eps = readDouble("Допуск eps для проверки схождения |w - y| (> 0)", 1e-12);
        if (c.mode == SimMode::FixedSteps) {
            c.n = readInt("Число шагов n", 1, 1000000);
        } else {
            c.holdSteps = 3;
            c.maxSteps = 100000;
        }

        cout << "\n";
        if (c.plant == PlantType::Linear)
            stability::reportInstability("1.1", stability::poleOfModel11(c.a), cout);
        else if (c.plant == PlantType::Nonlinear)
            stability::reportInstability("2.5", stability::poleOfModel25(c.a), cout);
        else
            stability::reportInstability("3.9", stability::poleOfModel39(), cout);

        if (c.plant == PlantType::Nonlinear && fabs(c.a) < 1.0) {
            double limit = fabs(c.b) / (1.0 - c.a);
            if (fabs(c.setpoint) >= limit)
                cout << "WARNING: для модели 2.5 выход не может превысить |b|/(1-a) = "
                     << limit << ", уставка недостижима\n";
        }

        SimResult r = runSimulation(c);

        const size_t maxPrint = 200;
        if (r.rows.size() <= maxPrint) {
            writeTable(cout, r.rows);
        } else {
            vector<SimRow> head(r.rows.begin(), r.rows.begin() + maxPrint);
            writeTable(cout, head);
            cout << "... показаны первые " << maxPrint << " строк из " << r.rows.size()
                 << ", полная таблица в " << outPath << "\n";
        }

        const SimRow& last = r.rows.back();
        bool converged = fabs(last.e) <= c.eps;

        cout << "\nШагов: " << r.rows.size() << ", y_кон = " << last.y
             << ", |e|_кон = " << fabs(last.e);
        if (c.mode == SimMode::UntilSettled)
            cout << (r.settled ? ", установившийся режим с шага " + to_string(r.settleStep)
                               : string(", установившийся режим НЕ достигнут"));
        cout << "\n";
        cout << (converged ? "СХОДИМОСТЬ: выход пришёл к заданному значению (|e| <= eps)\n"
                           : "СХОДИМОСТЬ: НЕТ, выход не достиг заданного значения "
                             "(измените Kp/Ki/Kd, n или пределы u)\n");

        filesystem::path p(outPath);
        if (p.has_parent_path()) filesystem::create_directories(p.parent_path());
        ofstream f(outPath);
        if (!f) {
            cerr << "Не удалось открыть " << outPath << "\n";
            return 1;
        }
        f << "# plant=" << static_cast<int>(c.plant)
          << ",mode=" << (c.mode == SimMode::FixedSteps ? "A" : "B")
          << ",sp=" << c.setpoint << ",kp=" << c.kp << ",ki=" << c.ki << ",kd=" << c.kd
          << ",dt=" << c.dt << ",a=" << c.a << ",b=" << c.b
          << ",y0=" << c.y0 << ",u0=" << c.u0
          << ",umin=" << c.uMin << ",umax=" << c.uMax << ",eps=" << c.eps
          << ",conv=" << (converged ? 1 : 0)
          << ",settled=" << (r.settled ? 1 : 0) << ",settle_step=" << r.settleStep << "\n";
        writeCsv(f, r.rows);
        cout << "Данные сохранены: " << outPath << "\n";
    } catch (const exception& ex) {
        cerr << "Ошибка: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
