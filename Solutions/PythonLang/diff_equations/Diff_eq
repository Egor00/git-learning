
import numpy as np
import sympy as sp
import matplotlib.pyplot as plt
from scipy.integrate import solve_ivp

# --------------------------------------------------
# 1. Исходная задача
# --------------------------------------------------

a = 3.0
b = 4.0
x0 = -1.0

def f(t, x):
    return t**2 + np.sqrt(max(x + 1.0, 0.0)) - 6.0


# --------------------------------------------------
# 2. Метод неопределённых коэффициентов
#
# z = t - 3, s = sqrt(z)
# x + 1 = c2*s^2 + c3*s^3 + ...
# --------------------------------------------------

def calculate_coefficients(N):
    s = sp.symbols('s')
    c = {2: sp.Integer(3)}

    for n in range(3, N + 1):
        # Известная часть ряда:
        # P = (x+1)/s^2
        P = sum(c[k] * s**(k - 2) for k in c)

        # Коэффициент при s^(n-3) в sqrt(P)
        sqrt_P = sp.series(
            sp.sqrt(P), s, 0, n - 2
        ).removeO()

        sqrt_coefficient = sp.expand(sqrt_P).coeff(s, n - 3)

        # Коэффициенты t^2 - 6 = 3 + 6s^2 + s^4
        forcing = 0
        if n == 4:
            forcing = 6
        elif n == 6:
            forcing = 1

        c[n] = sp.simplify(
            2 * (forcing + sqrt_coefficient) / n
        )

    return c


N = 10
coefficients = calculate_coefficients(N)

print("Коэффициенты ряда:")
for k in sorted(coefficients):
    print(f"c{k} =", coefficients[k])


def series_solution(t, number_of_terms):
    z = np.maximum(np.asarray(t) - 3.0, 0.0)
    result = -1.0 + np.zeros_like(z, dtype=float)

    keys = sorted(coefficients.keys())
    selected = keys[:number_of_terms]

    for k in selected:
        ck = float(sp.N(coefficients[k]))
        result += ck * z**(k / 2)

    return result


# --------------------------------------------------
# 3. Метод Эйлера
# --------------------------------------------------

def euler_method(f, a, b, x0, h):
    n = round((b - a) / h)
    t = np.linspace(a, b, n + 1)
    x = np.zeros(n + 1)
    x[0] = x0

    for i in range(n):
        x[i + 1] = x[i] + h * f(t[i], x[i])

    return t, x


# --------------------------------------------------
# 4. Метод Рунге-Кутты 4-го порядка
# --------------------------------------------------

def runge_kutta_4(f, a, b, x0, h):
    n = round((b - a) / h)
    t = np.linspace(a, b, n + 1)
    x = np.zeros(n + 1)
    x[0] = x0

    for i in range(n):
        k1 = f(t[i], x[i])
        k2 = f(t[i] + h/2, x[i] + h*k1/2)
        k3 = f(t[i] + h/2, x[i] + h*k2/2)
        k4 = f(t[i] + h, x[i] + h*k3)

        x[i + 1] = x[i] + h/6 * (
            k1 + 2*k2 + 2*k3 + k4
        )

    return t, x


# --------------------------------------------------
# 5. Метод средней точки (Нюстрём 2-го порядка)
# --------------------------------------------------

def nystrom_2(f, a, b, x0, h):
    n = round((b - a) / h)
    t = np.linspace(a, b, n + 1)
    x = np.zeros(n + 1)
    x[0] = x0

    for i in range(n):
        k1 = f(t[i], x[i])
        k2 = f(
            t[i] + h/2,
            x[i] + h*k1/2
        )

        x[i + 1] = x[i] + h*k2

    return t, x


# --------------------------------------------------
# 6. Эталонное численное решение
# --------------------------------------------------

reference = solve_ivp(
    lambda t, y: [f(t, y[0])],
    (a, b),
    [x0],
    method='DOP853',
    rtol=1e-12,
    atol=1e-14,
    dense_output=True
)

def exact_reference(t):
    # Это высокоточное численное решение,
    # а не аналитическое точное решение.
    return reference.sol(t)[0]


# --------------------------------------------------
# 7. Сравнение методов при разных шагах
# --------------------------------------------------

steps = [0.1, 0.05, 0.025]

methods = {
    "Эйлер": euler_method,
    "Рунге-Кутта 4": runge_kutta_4,
    "Нюстрём 2 (средняя точка)": nystrom_2
}

for method_name, method in methods.items():

    plt.figure(figsize=(9, 5))

    grid = np.linspace(a, b, 500)
    plt.plot(
        grid,
        exact_reference(grid),
        'k--',
        label='Высокоточное численное решение'
    )

    for h in steps:
        t, x = method(f, a, b, x0, h)
        plt.plot(t, x, marker='o', markersize=3,
                 label=f'h = {h}')

    plt.title(method_name)
    plt.xlabel('t')
    plt.ylabel('x(t)')
    plt.grid(True)
    plt.legend()
    plt.show()


# --------------------------------------------------
# 8. Расчёт погрешности и невязки
# --------------------------------------------------

print("\nСравнение методов:")
print(
    f"{'Метод':30s} {'h':>8s} "
    f"{'Макс. ошибка':>16s} {'Макс. невязка':>16s}"
)

for method_name, method in methods.items():
    for h in steps:
        t, x = method(f, a, b, x0, h)

        # Ошибка относительно высокоточного решения
        error = np.max(np.abs(x - exact_reference(t)))

        # Численная невязка:
        # x'_прибл. - f(t, x)
        derivative = np.gradient(x, t, edge_order=2)
        residual = derivative - np.array([
            f(ti, xi) for ti, xi in zip(t, x)
        ])

        max_residual = np.max(np.abs(residual))

        print(
            f"{method_name:30s} {h:8.3f} "
            f"{error:16.8e} {max_residual:16.8e}"
        )


# --------------------------------------------------
# 9. Графики степенного ряда при разном числе членов
# --------------------------------------------------

grid = np.linspace(a, b, 500)

plt.figure(figsize=(9, 5))
plt.plot(
    grid,
    exact_reference(grid),
    'k--',
    linewidth=2,
    label='Высокоточное численное решение'
)

for terms in [2, 3, 4, 5, 6, 8, 9]:
    plt.plot(
        grid,
        series_solution(grid, terms),
        label=f'{terms} членов'
    )

plt.title('Приближение решения степенным рядом')
plt.xlabel('t')
plt.ylabel('x(t)')
plt.grid(True)
plt.legend()
plt.show()
