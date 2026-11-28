# classi, ereditarieta', metodi speciali, proprieta'
class Punto:
    def __init__(self, x, y):
        self.x = x
        self.y = y

    def __add__(self, o):
        return Punto(self.x + o.x, self.y + o.y)

    def __eq__(self, o):
        return self.x == o.x and self.y == o.y

    def __repr__(self):
        return 'Punto(%d, %d)' % (self.x, self.y)


class Punto3(Punto):
    def __init__(self, x, y, z):
        super().__init__(x, y)
        self.z = z

    def __repr__(self):
        return 'Punto3(%d, %d, %d)' % (self.x, self.y, self.z)


class Cerchio:
    def __init__(self, r):
        self._r = r

    @property
    def area(self):
        return 3 * self._r * self._r

    @staticmethod
    def unita():
        return Cerchio(1)


p = Punto(1, 2) + Punto(3, 4)
print(p, p == Punto(4, 6), Punto3(1, 2, 3), isinstance(Punto3(0, 0, 0), Punto))
print(Cerchio(2).area, Cerchio.unita().area)
print([str(Punto(i, i)) for i in range(3)])
