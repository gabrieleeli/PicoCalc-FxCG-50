# Somme di frazioni egizie con la libreria frazioni (Program > LIB > INST frazioni)
from frazioni import Frazione, da_testo

somma = Frazione(0)
for d in (2, 3, 7, 42):
    somma = somma + Frazione(1, d)
    print("+ 1/%d = %s" % (d, somma))
print("misto di 22/7:", Frazione(22, 7).misto())
print("da testo:", da_testo("2 3/4") * 4)
print("ordinate:", sorted([Frazione(3, 4), Frazione(2, 3), Frazione(5, 6)]))
