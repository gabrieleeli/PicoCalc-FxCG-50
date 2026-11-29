# matplotl: una parabola, una retta e tre punti
import matplotl as plt
x = [i / 4 for i in range(-12, 13)]
plt.plot(x, [v * v for v in x], "b-")
plt.plot(x, [3 - v for v in x], "r")
plt.scatter([-2, 0, 2], [4, 0, 4])
plt.title("Parabola e retta")
plt.grid(True)
plt.show()
