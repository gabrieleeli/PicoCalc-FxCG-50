# turtle: una stella e un cerchio
import turtle
turtle.speed(0)
turtle.pencolor("red")
turtle.pensize(2)
turtle.penup()
turtle.goto(-70, 20)
turtle.pendown()
for i in range(5):
    turtle.forward(150)
    turtle.right(144)
turtle.penup()
turtle.goto(0, -90)
turtle.pendown()
turtle.color("blue")
turtle.circle(40)
turtle.penup()
turtle.goto(60, -70)
turtle.write("stella", True)
