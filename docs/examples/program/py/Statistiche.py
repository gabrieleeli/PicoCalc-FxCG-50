# Voti di una classe con la libreria statistica (Program > LIB > INST statistica)
import statistica as st

voti = [6, 7.5, 8, 5.5, 9, 7, 6.5, 8, 7, 10]
ore = [2, 4, 5, 1, 6, 3, 3, 5, 4, 7]
print("media", st.media(voti), "mediana", st.mediana(voti), "moda", st.moda(voti))
print("sigma", round(st.deviazione(voti), 4), "s", round(st.deviazione(voti, True), 4))
print("quartili", st.quartili(voti))
a, b, r = st.regressione_lineare(ore, voti)
print("voto = %.3f * ore + %.3f  (r = %.4f)" % (a, b, r))
