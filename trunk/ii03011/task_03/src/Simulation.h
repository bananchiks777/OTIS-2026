#ifndef SIMULATION_H
#define SIMULATION_H

/**
 * @file Simulation.h
 * @brief Замкнутая система «ПИД-регулятор + объект» и режимы симуляции.
 */

#include <iosfwd>
#include <memory>
#include <vector>
#include "Model.h"

/** @brief Выбор объекта управления (модели из ЛР №1). */
enum class PlantType {
    Linear = 1,     ///< модель 1.1: y(k+1) = a*y + b*u
    Nonlinear = 2,  ///< модель 2.5: нелинейная с насыщением
    Integrator = 3  ///< модель 3.9: Эйлер для dy/dt = b*tanh(u)
};

/** @brief Режим симуляции. */
enum class SimMode {
    FixedSteps,   ///< Режим А: ровно n шагов
    UntilSettled  ///< Режим Б: до |e| <= eps
};

/** @brief Параметры симуляции. */
struct SimConfig {
    PlantType plant = PlantType::Linear;
    double a = 0.9;              ///< параметр объекта a
    double b = 1.0;              ///< параметр объекта b
    double kp = 0.5;             ///< пропорциональный коэффициент
    double ki = 0.1;             ///< интегральный коэффициент
    double kd = 0.0;             ///< дифференциальный коэффициент
    double setpoint = 5.0;       ///< заданное значение w
    double dt = 1.0;             ///< шаг квантования (для модели 3.9 это h)
    double y0 = 0.0;             ///< начальное значение выхода y(0)
    double u0 = 0.0;             ///< начальное значение управляющего сигнала u(0)
    double uMin = -100.0;        ///< нижний предел актуатора
    double uMax = 100.0;         ///< верхний предел актуатора
    SimMode mode = SimMode::FixedSteps;
    int n = 100;                 ///< число шагов (режим А)
    double eps = 0.01;           ///< допуск по ошибке (режим Б)
    int holdSteps = 3;           ///< сколько шагов подряд |e| <= eps
    int maxSteps = 100000;       ///< защита от бесконечного цикла (режим Б)
};

/** @brief Одна строка результатов. */
struct SimRow {
    int k = 0;
    double t = 0.0;
    double w = 0.0;
    double y = 0.0;
    double u = 0.0;
    double e = 0.0;
};

/** @brief Результат симуляции. */
struct SimResult {
    std::vector<SimRow> rows;
    bool settled = false;  ///< достигнут ли установившийся режим (режим Б)
    int settleStep = -1;   ///< первый шаг, с которого |e| <= eps держится holdSteps шагов
};

/** @brief Фабрика объектов управления. Бросает std::invalid_argument при неверном типе. */
std::unique_ptr<Model> makePlant(PlantType type, double a, double b, double h);

/**
 * @brief Запуск симуляции в выбранном режиме.
 * @throws std::invalid_argument при некорректных параметрах
 */
SimResult runSimulation(const SimConfig& cfg);

/** @brief Строгая таблица в поток (для консоли). */
void writeTable(std::ostream& out, const std::vector<SimRow>& rows);

/** @brief CSV с заголовком k,t,w,y,u,e. */
void writeCsv(std::ostream& out, const std::vector<SimRow>& rows);

#endif
```[cite: 13]

`Simulation.cpp`, `StabilityAnalyzer.cpp`, `StabilityAnalyzer.h` и `visual.py` в приложенном виде критических замечаний из списка PR #279 не содержат (в `StabilityAnalyzer.h` можно при желании убрать лишний `#include <ostream>`, так как там уже есть `<iosfwd>`)[cite: 12, 14, 15, 16]. После замены `Simulation.h`, `main.cpp` и `PidController.cpp` прогоните `run_all.bat`, закоммитьте и запушьте в `task_03`, чтобы проверить новый отчёт SonarCloud[cite: 6, 9, 11, 13].

