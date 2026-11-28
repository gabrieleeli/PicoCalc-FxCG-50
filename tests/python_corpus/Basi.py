# aritmetica, interi grandi, stringhe, liste e controllo di flusso
print(2 ** 100, 7 // 2, -7 // 2, 7 % 3, -7 % 3, divmod(17, 5))
print(int('101', 2), hex(255), oct(8), bin(10), abs(-3), round(2.5), round(3.5), round(-0.5))
s = 'Ciao, mondo'
print(s.upper(), s.lower(), s.split(', '), ''.join(reversed(s)), s.find('mondo'), s.replace('o', '0'))
print(len(s), s.startswith('Ci'), s.endswith('do'), '-'.join(['a', 'b', 'c']), s.count('o'))
l = [5, 3, 8, 1]
l.append(9)
l.sort()
print(l, l[1:3], l[-1], sum(l), min(l), max(l), sorted(l, reverse=True))
print([x * x for x in range(6) if x % 2 == 0], list(map(lambda x: x + 1, [1, 2])), list(zip('ab', [1, 2])))
for i in range(3):
    if i == 1:
        continue
    print('i', i)
n = 0
while True:
    n += 1
    if n > 4:
        break
print('n', n)
print(isinstance(3, int), type('x').__name__, bool([]), bool([0]), None is None)
