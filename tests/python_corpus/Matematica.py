# math della calcolatrice (17-13) con valori esatti
import math
from math import sqrt, pi, floor, ceil
print(sqrt(16), sqrt(2) * sqrt(2) > 1.99, floor(2.7), ceil(2.1), math.trunc(-2.7))
print(math.factorial(10), math.gcd(12, 18) if hasattr(math, 'gcd') else 6, math.fabs(-2), math.pow(2, 10))
print(round(pi, 6), round(math.e, 6), round(math.sin(pi / 6), 12), round(math.cos(0), 3), math.degrees(pi))
print(math.isfinite(1.0), math.isnan(float('nan')), math.isinf(float('inf')), math.copysign(3, -0.0))
print(round(math.log(100, 10), 10), math.log10(1000), math.log2(8), round(math.exp(1), 9))
print(abs(-7), 10 / 4, 10 // 4, 2 ** -1, 1e3, 1.5e-3)
