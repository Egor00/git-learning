
import numpy as np
import matplotlib.pyplot as plt
import sympy as sp

from scipy.integrate import solve_ivp


# ============================================================
# 1. ИСХОДНЫЕ ДАННЫЕ
# ============================================================

a = 3.0
b = 4.0
x0 = -1.0 + 0j

steps = [0.1, 0.05, 0.025]

# Число членов ряда Тейлора
N = 5

# Интервал для графиков рядов
t_series = np.linspace(3.0, 3.05, 300)


# ============================================================
# 2. ПРАВИЛО ВЫЧИСЛЕНИЯ КОМПЛЕКСНОГО КОРНЯ
# ============================================================

def sqrt_branch(x):
    """
    Выбираем ветвь квадратного корня,
    для которой sqrt(-1) = i.
    """

    return 1j * np.sqrt(1 - (x + 1))


# ============================================================
# 3. ПРАВАЯ ЧАСТЬ ДИФФЕРЕНЦИАЛЬНОГО УРАВНЕНИЯ
# ============================================================

def f(t, x):
    return t**2 + sqrt_branch(x) - 6


# ============================================================
# 4. МЕТОД ЭЙЛЕРА
# ============================================================

def euler_method(a, b, x0, h):

    n = round((b - a) / h)
    h = (b - a) / n

    t = np.linspace(a, b, n + 1)
    x = np.zeros(n + 1, dtype=complex)

    x[0] = x0

    for k in range(n):

        x[k + 1] = (
            x[k] + h * f(t[k], x[k])
        )

    return t, x


# ============================================================
# 5. МЕТОД РУНГЕ-КУТТЫ 4-ГО ПОРЯДКА
# ============================================================

def runge_kutta_4(a, b, x0, h):

    n = round((b - a) / h)
    h = (b - a) / n

    t = np.linspace(a, b, n + 1)
    x = np.zeros(n + 1, dtype=complex)

    x[0] = x0

    for k in range(n):

        k1 = h * f(t[k], x[k])

        k2 = h * f(
            t[k] + h / 2,
            x[k] + k1 / 2
        )

        k3 = h * f(
            t[k] + h / 2,
            x[k] + k2 / 2
        )

        k4 = h * f(
            t[k] + h,
            x[k] + k3
        )

        x[k + 1] = x[k] + (
            k1 + 2*k2 + 2*k3 + k4
        ) / 6

    return t, x


# ============================================================
# 6. МЕТОД НЮСТРЁМА 2-ГО ПОРЯДКА
#    (ЯВНЫЙ МЕТОД СРЕДНЕЙ ТОЧКИ)
# ============================================================

def nystrom_method(a, b, x0, h):

    n = round((b - a) / h)
    h = (b - a) / n

    t = np.linspace(a, b, n + 1)
    x = np.zeros(n + 1, dtype=complex)

    x[0] = x0

    for k in range(n):

        k1 = h * f(t[k], x[k])

        k2 = h * f(
            t[k] + h / 2,
            x[k] + k1 / 2
        )

        x[k + 1] = x[k] + k2

    return t, x


# ============================================================
# 7. ЭТАЛОННОЕ РЕШЕНИЕ ВЫСОКОЙ ТОЧНОСТИ
# ============================================================

reference = solve_ivp(
    f,
    (a, b),
    [x0],
    method="DOP853",
    rtol=1e-12,
    atol=1e-14,
    dense_output=True,
    max_step=0.001
)

if not reference.success:
    raise RuntimeError(reference.message)


def exact_reference(t):
    return reference.sol(t)[0]


# ============================================================
# 8. ВЫЧИСЛЕНИЕ НЕВЯЗКИ
# ============================================================

def calculate_residual(t, x):

    # Численное дифференцирование
    derivative = np.gradient(x, t, edge_order=2)

    # R(t) = x'(t) - f(t,x(t))
    residual = derivative - np.array([
        f(ti, xi) for ti, xi in zip(t, x)
    ])

    return residual


# ============================================================
# 9. СТЕПЕННОЙ РЯД МЕТОДОМ НЕОПРЕДЕЛЕННЫХ КОЭФФИЦИЕНТОВ
# ============================================================

def calculate_coefficients(N):

    z = sp.symbols('z')

    coefficients = sp.symbols(
        'a1:' + str(N + 1)
    )

    u = sum(
        coefficients[k-1] * z**k
        for k in range(1, N + 1)
    )

    # x = -1 + u
    #
    # sqrt(x) = i * sqrt(1-u)

    sqrt_series = sp.series(
        sp.sqrt(1 - u),
        z,
        0,
        N
    ).removeO()

    x_series = -1 + u

    # t = z + 3
    # t^2 - 6 = z^2 + 6z + 3

    rhs = (
        z**2 + 6*z + 3
        + sp.I * sqrt_series
    )

    equation = sp.diff(x_series, z) - rhs

    result = {}

    for k in range(1, N + 1):

        expression = sp.expand(
            equation
        ).coeff(z, k - 1).subs(result)

        solution = sp.solve(
            expression,
            coefficients[k - 1]
        )[0]

        result[coefficients[k - 1]] = sp.simplify(
            solution
        )

    return [
        result[coefficients[k]]
        for k in range(N)
    ]


coeffs = calculate_coefficients(N)


print("\n===================================")
print("КОЭФФИЦИЕНТЫ СТЕПЕННОГО РЯДА")
print("===================================")

for k, coefficient in enumerate(coeffs, start=1):

    print(f"a{k} =", coefficient)


# ============================================================
# 10. ФУНКЦИЯ ВЫЧИСЛЕНИЯ РЯДА ТЕЙЛОРА
# ============================================================

def taylor_solution(t, number_of_terms):

    z = t - 3

    result = -1.0 + 0j

    for k in range(number_of_terms):

        coefficient = complex(
            sp.N(coeffs[k])
        )

        result += coefficient * z**(k + 1)

    return result


# ============================================================
# 11. ГРАФИКИ РЯДОВ ТЕЙЛОРА
# ============================================================

plt.figure(figsize=(11, 6))

for m in range(1, N + 1):

    values = taylor_solution(t_series, m)

    plt.plot(
        t_series,
        values.real,
        label=f"{m} членов"
    )

plt.title("Приближение решения рядом Тейлора (Re)")
plt.xlabel("t")
plt.ylabel("Re(x)")
plt.grid()
plt.legend()
plt.tight_layout()
plt.show()


plt.figure(figsize=(11, 6))

for m in range(1, N + 1):

    values = taylor_solution(t_series, m)

    plt.plot(
        t_series,
        values.imag,
        label=f"{m} членов"
    )

plt.title("Приближение решения рядом Тейлора (Im)")
plt.xlabel("t")
plt.ylabel("Im(x)")
plt.grid()
plt.legend()
plt.tight_layout()
plt.show()


# ============================================================
# 12. ЧИСЛЕННОЕ РЕШЕНИЕ ТРЕМЯ МЕТОДАМИ
# ============================================================

methods = {
    "Эйлер": euler_method,
    "Рунге-Кутта 4": runge_kutta_4,
    "Нюстрём 2": nystrom_method
}

results = {}


for method_name, method in methods.items():

    results[method_name] = {}

    for h in steps:

        t, x = method(a, b, x0, h)

        results[method_name][h] = (t, x)


# ============================================================
# 13. ГРАФИК ДЕЙСТВИТЕЛЬНОЙ ЧАСТИ
# ============================================================

for method_name in methods:

    plt.figure(figsize=(11, 6))

    for h in steps:

        t, x = results[method_name][h]

        plt.plot(
            t,
            x.real,
            marker='.',
            markersize=3,
            label=f"h = {h}"
        )

    plt.plot(
        t_series if False else np.linspace(a, b, 500),
        exact_reference(np.linspace(a, b, 500)).real,
        'k--',
        label="Эталонное решение"
    )

    plt.title(
        f"{method_name}: действительная часть"
    )

    plt.xlabel("t")
    plt.ylabel("Re(x)")
    plt.grid()
    plt.legend()
    plt.tight_layout()
    plt.show()


# ============================================================
# 14. ГРАФИК МНИМОЙ ЧАСТИ
# ============================================================

for method_name in methods:

    plt.figure(figsize=(11, 6))

    for h in steps:

        t, x = results[method_name][h]

        plt.plot(
            t,
            x.imag,
            marker='.',
            markersize=3,
            label=f"h = {h}"
        )

    grid = np.linspace(a, b, 500)

    plt.plot(
        grid,
        exact_reference(grid).imag,
        'k--',
        label="Эталонное решение"
    )

    plt.title(
        f"{method_name}: мнимая часть"
    )

    plt.xlabel("t")
    plt.ylabel("Im(x)")
    plt.grid()
    plt.legend()
    plt.tight_layout()
    plt.show()


# ============================================================
# 15. ТАБЛИЦА ПОГРЕШНОСТЕЙ И НЕВЯЗОК
# ============================================================

print("\n===================================")
print("ТАБЛИЦА ПОГРЕШНОСТЕЙ")
print("===================================")

print(
    f"{'Метод':<18} "
    f"{'h':<10} "
    f"{'Ошибка':<18} "
    f"{'Невязка':<18}"
)

for method_name in methods:

    for h in steps:

        t, x = results[method_name][h]

        reference_values = exact_reference(t)

        error = np.max(
            np.abs(x - reference_values)
        )

        residual = calculate_residual(t, x)

        max_residual = np.max(
            np.abs(residual)
        )

        print(
            f"{method_name:<18} "
            f"{h:<10.4f} "
            f"{error:<18.8e} "
            f"{max_residual:<18.8e}"
        )


# ============================================================
# 16. СРАВНЕНИЕ РЕШЕНИЙ В КОНЕЧНОЙ ТОЧКЕ
# ============================================================

print("\n===================================")
print("ЗНАЧЕНИЯ В КОНЕЧНОЙ ТОЧКЕ")
print("===================================")

for method_name in methods:

    for h in steps:

        t, x = results[method_name][h]

        print(
            f"{method_name}, h={h}: "
            f"x({b}) = {x[-1]}"
        )


# ============================================================
# 17. ГРАФИК НЕВЯЗКИ
# ============================================================

for method_name in methods:

    plt.figure(figsize=(11, 6))

    for h in steps:

        t, x = results[method_name][h]

        residual = calculate_residual(t, x)

        plt.plot(
            t,
            np.abs(residual),
            label=f"h = {h}"
        )

    plt.title(f"Невязка метода {method_name}")
    plt.xlabel("t")
    plt.ylabel("|R(t)|")
    plt.grid()
    plt.legend()
    plt.tight_layout()
    plt.show()


print("\nВсе вычисления завершены.")
