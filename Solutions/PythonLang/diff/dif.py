
import numpy as np
import matplotlib.pyplot as plt

def f(t, x):
    return t**2 + np.sqrt(x + 2) - 6



def euler_method(t0, x0, T, h):
    n = int(round((T - t0) / h))

    t = np.linspace(t0, T, n + 1)
    x = np.zeros(n + 1)
    x[0] = x0

    for i in range(n):
        x[i + 1] = x[i] + h * f(t[i], x[i])

    return t, x



def runge_kutta_method(t0, x0, T, h):
    n = int(round((T - t0) / h))

    t = np.linspace(t0, T, n + 1)
    x = np.zeros(n + 1)
    x[0] = x0

    for i in range(n):
        k1 = f(t[i], x[i])
        k2 = f(t[i] + h / 2, x[i] + h * k1 / 2)
        k3 = f(t[i] + h / 2, x[i] + h * k2 / 2)
        k4 = f(t[i] + h, x[i] + h * k3)

        x[i + 1] = x[i] + h / 6 * (k1 + 2*k2 + 2*k3 + k4)

    return t, x



t0 = 3
x0 = -1
T = 5


steps = [0.1, 0.05]


h_ref = 0.0001
t_ref, x_ref = runge_kutta_method(t0, x0, T, h_ref)



results = {}

for h in steps:
    t_e, x_e = euler_method(t0, x0, T, h)
    t_rk, x_rk = runge_kutta_method(t0, x0, T, h)

    results[h] = { "euler": (t_e, x_e), "rk4": (t_rk, x_rk) }



plt.figure(figsize=(10, 6))

plt.plot(t_ref, x_ref, label="Эталонное решение (RK4, h=0.0001)", linewidth=2)

for h in steps:
    t_e, x_e = results[h]["euler"]
    t_rk, x_rk = results[h]["rk4"]

    plt.plot(t_e, x_e, "o--", label=f"Эйлер, h={h}")
    plt.plot(t_rk, x_rk, "s--", label=f"Рунге-Кутта 4, h={h}")

plt.xlabel("t")
plt.ylabel("x(t)")
plt.title("Сравнение численных методов")
plt.grid(True)
plt.legend()
plt.show()



plt.figure(figsize=(10, 6))

for h in steps:
    t_e, x_e = results[h]["euler"]
    t_rk, x_rk = results[h]["rk4"]

    x_ref_e = np.interp(t_e, t_ref, x_ref)
    x_ref_rk = np.interp(t_rk, t_ref, x_ref)

    error_e = np.abs(x_ref_e - x_e)
    error_rk = np.abs(x_ref_rk - x_rk)

    plt.plot(t_e, error_e, "o--", label=f"Эйлер, h={h}")
    plt.plot(t_rk, error_rk, "s--", label=f"Рунге-Кутта 4, h={h}")

plt.xlabel("t")
plt.ylabel("Абсолютная погрешность")
plt.title("Сравнение погрешностей численных методов")
plt.grid(True)
plt.legend()
plt.show()



print("Результаты расчётов:")
print("t\tЭйлер h=0.1\tРК4 h=0.1\tЭйлер h=0.05\tРК4 h=0.05")

for i in range(len(results[0.1]["euler"][0])):
    t = results[0.1]["euler"][0][i]

    euler_01 = results[0.1]["euler"][1][i]
    rk_01 = results[0.1]["rk4"][1][i]


    euler_005 = results[0.05]["euler"][1][2*i]
    rk_005 = results[0.05]["rk4"][1][2*i]

    print(f"{t:.2f}\t{euler_01:.6f}\t{rk_01:.6f}" f"\t{euler_005:.6f}\t{rk_005:.6f}")
