# input() con i numeri
n = int(input('Quanti? '))
tot = 0
for i in range(n):
    v = float(input('Valore: '))
    tot += v
print('Somma:', tot)
print('Media:', round(tot / n, 4))
nome = input()
print('Ciao ' + nome + '!')
