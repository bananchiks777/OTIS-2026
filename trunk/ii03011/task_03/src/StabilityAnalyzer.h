#ifndef STABILITY_ANALYZER_H
#define STABILITY_ANALYZER_H

/**
 * @file StabilityAnalyzer.h
 * @brief Проверка устойчивости дискретных моделей из ЛР №1.
 */

#include <iosfwd>
#include <ostream>
#include <string>

namespace stability {

/** @brief Проверяет, лежит ли полюс строго внутри единичного круга (|z| < 1). */
bool isPoleStable(double pole);

/** @brief Полюс линейной модели 1.1: z = a. */
double poleOfModel11(double a);

/** @brief Полюс нелинейной модели 2.5 (по линейной части): z = a. */
double poleOfModel25(double a);

/** @brief Полюс модели 3.9 (интегратор): z = 1. */
double poleOfModel39();

/**
 * @brief Печатает предупреждение в поток, если модель неустойчива.
 * @return true, если предупреждение было выведено
 */
bool reportInstability(const std::string& modelName, double pole, std::ostream& out);

}  // namespace stability

#endif
