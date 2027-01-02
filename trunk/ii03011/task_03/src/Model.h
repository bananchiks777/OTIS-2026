#ifndef MODEL_H
#define MODEL_H

/**
 * @file Model.h
 * @brief Объекты управления из ЛР №1: общий интерфейс и три модели.
 */

/**
 * @brief Интерфейс объекта управления.
 *
 * По текущему выходу y(k) и входу u(k) объект даёт следующий выход y(k+1).
 * Параметры хранят сами модели, интерфейс их не знает.
 */
class Model {
public:
    virtual ~Model() = default;

    /**
     * @brief Один шаг модели.
     * @param y текущее значение выхода y(k)
     * @param u текущее значение входа u(k)
     * @return выход на следующем шаге y(k+1)
     */
    virtual double calculate(double y, double u) = 0;
};

/** @brief Линейная модель 1.1: y(k+1) = a*y + b*u. */
class Model11 final : public Model {
public:
    /** @param a коэффициент при выходе @param b коэффициент при входе */
    Model11(double a, double b);
    double calculate(double y, double u) override;

private:
    double feedback_;   ///< коэффициент a
    double inputGain_;  ///< коэффициент b
};

/** @brief Нелинейная модель 2.5: y(k+1) = a*y + b*sign(u)*(1 - exp(-|u|)). */
class Model25 final : public Model {
public:
    /** @param a коэффициент при выходе @param b предельное значение отклика на вход */
    Model25(double a, double b);
    double calculate(double y, double u) override;

private:
    double feedback_;   ///< коэффициент a
    double inputGain_;  ///< коэффициент b
};

/** @brief Модель 3.9, метод Эйлера для dy/dt = b*tanh(u): y(k+1) = y + h*b*tanh(u). */
class Model39 final : public Model {
public:
    /** @param b коэффициент b @param h шаг Эйлера */
    Model39(double b, double h);
    double calculate(double y, double u) override;

private:
    double stepGain_;  ///< произведение h*b, считается один раз
};

#endif
