#!/usr/bin/env python3
"""Scripts de entradas para Last Bronx (vf2run --script): monedas, start y jugar al azar.

  tools/lb_script.py 1p|vs <semilla> <frames> > salida.txt

Entradas pseudoaleatorias con semilla fija (reproducibles). Pulsa Start de vez en cuando para
pasar las pantallas que lo esperan (continuar, selección)."""
import random, sys

modo, semilla, total = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
r = random.Random(semilla)
print(f'# Last Bronx: partida {modo} al azar (semilla {semilla}), generado por tools/lb_script.py')
print('at 1000')
for _ in range(4):
    print('press coin1 6'); print('wait 20')
print('press start1 6'); print('wait 30')
if modo == 'vs':
    print('press start2 6'); print('wait 30')
frame = 1000 + 4 * 26 + 36 + (36 if modo == 'vs' else 0)
dirs = ['up', 'down', 'left', 'right', 'up+{p}right', 'down+{p}left', 'down+{p}right']
botones = ['punch', 'kick', 'guard', 'punch+{p}kick', 'guard+{p}punch', 'guard+{p}kick']
jug = ['p1', 'p2'] if modo == 'vs' else ['p1']
while frame < total:
    if r.random() < 0.01:
        print('press start1 6'); print('press coin1 6'); frame += 12; continue
    acciones = []
    for p in jug:
        k = r.random()
        if k < 0.45: acciones.append(p + r.choice(botones).format(p=p))
        elif k < 0.85: acciones.append(p + r.choice(dirs).format(p=p))
    n = r.randint(3, 12)
    if acciones: print(f'press {"+".join(acciones)} {n}')
    else: print(f'wait {n}')
    frame += n
