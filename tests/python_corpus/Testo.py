# formati di testo e f-string
x = 3.14159
print('%.2f %5d|%-5s|%x %e' % (x, 42, 'ab', 255, 12345.678))
print('{} {:>6} {:<4}| {:^7} {:08.3f}'.format('a', 'b', 'c', 'd', x))
print(f'{x:.3f} {2 ** 10} {"s" * 3} {len("ciao")}')
print(str(12), repr('a'), chr(65), ord('a'), 'a' < 'b', 'ab' * 2)
print('riga1\nriga2', 'tab\tfine')
print(' spazi '.strip(), 'a,b,,c'.split(','), '  x'.lstrip(), 'Titolo grande'.upper(), ''.join(reversed('abc')))
