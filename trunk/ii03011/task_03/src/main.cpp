#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include "Simulation.h"
#include "StabilityAnalyzer.h"

namespace {

class InputClosedError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string_view trimView(std::string_view s)
{
    const std::size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string_view::npos) {
        return {};
    }
    const std::size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

std::string readLine(std::string_view prompt)
{
    std::cout << prompt << ": ";
    std::string s;
    if (!std::getline(std::cin, s)) {
        throw InputClosedError("ввод закрыт");
    }
    return std::string(trimView(s));
}

std::optional<double> parseDoubleStrict(const std::string& s)
{
    try {
        std::size_t pos = 0;
        const double v = std::stod(s, &pos);
        if (pos != s.size() || !std::isfinite(v)) {
            return std::nullopt;
        }
        return v;
    } catch (const std::invalid_argument&) {
        // Нечисловой ввод: сообщаем вызывающему коду для повторного запроса.
        return std::nullopt;
    } catch (const std::out_of_range&) {
        // Значение вне диапазона double: просим повторить ввод.
        return std::nullopt;
    }
}

std::optional<int> parseIntStrict(const std::string& s)
{
    try {
        std::size_t pos = 0;
        const int v = std::stoi(s, &pos);
        if (pos != s.size()) {
            return std::nullopt;
        }
        return v;
    } catch (const std::invalid_argument&) {
        // Нецелочисленный ввод: просим повторить ввод.
        return std::nullopt;
    } catch (const std::out_of_range&) {
        // Значение вне диапазона int: просим повторить ввод.
        return std::nullopt;
    }
}

double readDouble(std::string_view prompt, double lo = -1e12, double hi = 1e12)
{
    while (true) {
        std::string s = readLine(prompt);
        std::replace(s.begin(), s.end(), ',', '.');
        if (const auto v = parseDoubleStrict(s); v && *v >= lo && *v <= hi) {
            return *v;
        }
        std::cout << "  Некорректный ввод, повторите.\n";
    }
}

int readInt(std::string_view prompt, int lo, int hi)
{
    while (true) {
        const std::string s = readLine(prompt);
        if (const auto v = parseIntStrict(s); v && *v >= lo && *v <= hi) {
            return *v;
        }
        std::cout << "  Введите целое число от " << lo << " до " << hi << ".\n";
    }
}

SimMode readMode()
{
    while (true) {
        const std::string s = readLine("Режим (A - n шагов, B - до |e| <= eps)");
        if (s == "A" || s == "a" || s == "А" || s == "а") {
            return SimMode::FixedSteps;
        }
        if (s == "B" || s == "b" || s == "Б" || s == "б") {
            return SimMode::UntilSettled;
        }
        std::cout << "  Введите A или B.\n";
    }
}

SimConfig readSimConfig()
{
    SimConfig c;
    std::cout << "=== ПИД-регулирование объектов из ЛР №1 ===\n";
    std::cout << "Объекты: 1 - линейная 1.1, 2 - нелинейная 2.5, 3 - интегратор 3.9\n";
    c.plant = static_cast<PlantType>(readInt("Объект (1-3)", 1, 3));

    if (c.plant != PlantType::Integrator) {
        c.a = readDouble("Коэффициент a");
    }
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
        if (c.uMin < c.uMax) {
            break;
        }
        std::cout << "  u_min должен быть меньше u_max.\n";
    }

    c.mode = readMode();
    c.eps = readDouble("Допуск eps для проверки схождения |w - y| (> 0)", 1e-12);
    if (c.mode == SimMode::FixedSteps) {
        c.n = readInt("Число шагов n", 1, 1000000);
    } else {
        c.holdSteps = 3;
        c.maxSteps = 100000;
    }
    return c;
}

void printStabilityWarnings(const SimConfig& c)
{
    std::cout << "\n";
    if (c.plant == PlantType::Linear) {
        stability::reportInstability("1.1", stability::poleOfModel11(c.a), std::cout);
    } else if (c.plant == PlantType::Nonlinear) {
        stability::reportInstability("2.5", stability::poleOfModel25(c.a), std::cout);
    } else {
        stability::reportInstability("3.9", stability::poleOfModel39(), std::cout);
    }

    if (c.plant == PlantType::Nonlinear && std::fabs(c.a) < 1.0) {
        const double limit = std::fabs(c.b) / (1.0 - c.a);
        if (std::fabs(c.setpoint) >= limit) {
            std::cout << "WARNING: для модели 2.5 выход не может превысить |b|/(1-a) = "
                      << limit << ", уставка недостижима\n";
        }
    }
}

void printResults(const SimConfig& c, const SimResult& r, std::string_view outPath, bool converged)
{
    if (const std::size_t maxPrint = 200; r.rows.size() <= maxPrint) {
        writeTable(std::cout, r.rows);
    } else {
        const std::vector<SimRow> head(r.rows.begin(), r.rows.begin() + static_cast<std::ptrdiff_t>(maxPrint));
        writeTable(std::cout, head);
        std::cout << "... показаны первые " << maxPrint << " строк из " << r.rows.size()
                  << ", полная таблица в " << outPath << "\n";
    }

    const SimRow& last = r.rows.back();
    std::cout << "\nШагов: " << r.rows.size() << ", y_кон = " << last.y
              << ", |e|_кон = " << std::fabs(last.e);
    if (c.mode == SimMode::UntilSettled) {
        std::cout << (r.settled ? ", установившийся режим с шага " + std::to_string(r.settleStep)
                                : std::string(", установившийся режим НЕ достигнут"));
    }
    std::cout << "\n";
    std::cout << (converged ? "СХОДИМОСТЬ: выход пришёл к заданному значению (|e| <= eps)\n"
                            : "СХОДИМОСТЬ: НЕТ, выход не достиг заданного значения "
                              "(измените Kp/Ki/Kd, n или пределы u)\n");
}

bool saveCsvReport(const SimConfig& c, const SimResult& r, const std::string& outPath, bool converged)
{
    if (const std::filesystem::path p(outPath); p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path());
    }
    std::ofstream f(outPath);
    if (!f) {
        std::cerr << "Не удалось открыть " << outPath << "\n";
        return false;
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
    std::cout << "Данные сохранены: " << outPath << "\n";
    return true;
}

}  // namespace

int main(int argc, char** argv)
{
    const std::string outPath = (argc > 1) ? argv[1] : "results/last.csv";

    try {
        const SimConfig c = readSimConfig();
        printStabilityWarnings(c);

        const SimResult r = runSimulation(c);
        const bool converged = std::fabs(r.rows.back().e) <= c.eps;

        printResults(c, r, outPath, converged);
        if (!saveCsvReport(c, r, outPath, converged)) {
            return 1;
        }
    } catch (const InputClosedError& ex) {
        std::cerr << "Ошибка ввода: " << ex.what() << "\n";
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
