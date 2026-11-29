# casioplot: un'onda sulla tela di 384 x 192 punti e il testo nelle tre dimensioni
from casioplot import *
from math import sin, pi
clear_screen()
for x in range(384):
    set_pixel(x, 96, (160, 160, 160))
    set_pixel(x, int(96 - 60 * sin(2 * pi * x / 192)), (0, 0, 255))
draw_string(4, 4, "small", (0, 0, 0), "small")
draw_string(4, 20, "medium", (200, 0, 0), "medium")
draw_string(4, 40, "large", (0, 140, 0), "large")
show_screen()
