#ifndef INPUT_H
#define INPUT_H

/**
 * @file Input.h
 * @brief Типовые входные воздействия для проверки объектов управления.
 */

namespace signals {

/** @brief Вид входного воздействия. */
enum class Kind {
    Step,     ///< скачок: постоянное значение
    Impulse,  ///< импульс: ненулевое значение только в начальный момент
    Harmonic  ///< синусоида
};

/**
 * @brief Значение воздействия в момент времени t.
 * @param kind вид воздействия
 * @param t время
 * @param amplitude амплитуда (по умолчанию 1)
 * @return значение сигнала
 */
double sample(Kind kind, double t, double amplitude = 1.0);

/**
 * @brief Короткое название воздействия.
 * @param kind вид воздействия
 * @return "step", "impulse" или "harmonic"
 */
const char* nameOf(Kind kind);

}  // namespace signals

#endif
