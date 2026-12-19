"""Local, read-only MCU-Link display. Close this window to release the UART."""
import argparse
import glob
import os
import termios
import time
import tkinter as tk
import tty
from collections import deque
from sensors import PACKET

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--port', help='MCU-Link serial port, e.g. /dev/cu.usbmodem123')
args = parser.parse_args()

BG, FG, MUTED, GREEN = '#11202b', '#f3f8fc', '#a5baca', '#50e6b4'
root = tk.Tk()
root.title('Hackaton  ·  Senzori de linie')
root.resizable(False, False)
canvas = tk.Canvas(root, width=840, height=418, bg=BG, highlightthickness=0)
canvas.pack()


def label(x, y, text, size=14, color=FG, anchor='w', font='Helvetica Neue'):
    return canvas.create_text(x, y, text=text, fill=color, anchor=anchor,
                              font=(font, size, 'bold'))


label(32, 33, 'Bara de senzori', 24)
status = label(808, 33, 'Conectare…', 15, GREEN, 'e')
label(32, 74, '←  STÂNGA', 12, MUTED)
label(420, 74, 'Privind în sensul de mers', 13, MUTED, 'center')
label(808, 74, 'DREAPTA  →', 12, MUTED, 'e')
cards = []
for i in range(8):
    x = 77 + 98 * i
    label(x, 110, f'S{17-i}', 16, FG, 'center', 'Menlo')
    rect = canvas.create_rectangle(x-44, 130, x+44, 231, fill=BG, outline='#526876')
    number = label(x, 166, '–', 33, FG, 'center', 'Menlo')
    tone = label(x, 211, '', 13, FG, 'center')
    cards.append((rect, number, tone))
label(32, 262, 'Ultimele 10 secunde', 13, MUTED)
label(808, 262, '0 = alb     1 = negru', 13, MUTED, 'e')
canvas.create_rectangle(32, 280, 808, 338, outline='', fill='#223644')
summary = label(32, 367, 'Se așteaptă date…', 16)
hex_value = label(808, 367, '', 16, GREEN, 'e', 'Menlo')
label(32, 397, 'FRDM-MCXN947   /   USB   /   4 citiri pe secundă în repaus   /   DIP 1 pe OFF pentru monitorizare', 13, MUTED)
history = deque(maxlen=40)
fd = None
last = retry = 0
buf = b''


def disconnect():
    global fd
    if fd is not None:
        try:
            if original is not None:
                termios.tcsetattr(fd, termios.TCSANOW, original)
        except (termios.error, OSError):
            pass
        os.close(fd)
        fd = None


def show(value, center, dip, state):
    global last
    if time.monotonic() - last > 1.2:
        history.clear()
    last = time.monotonic()
    history.append(value)
    canvas.itemconfigure(status, text='●  LIVE   /   USB', fill=GREEN)
    for i, (rect, number, tone) in enumerate(cards):
        black = (value >> i) & 1
        ink = FG if black else '#121c26'
        canvas.itemconfigure(rect, fill='#03080e' if black else '#ffffff')
        canvas.itemconfigure(number, text=str(black), fill=ink)
        canvas.itemconfigure(tone, text='NEGRU' if black else 'ALB', fill=ink)
    canvas.delete('trace')
    for row, sample in enumerate(reversed(history)):
        y = 336 - row * 1.4
        for i in range(8):
            canvas.create_rectangle(33+i*98, y-1.4, 121+i*98, y,
                                    fill='#03080e' if sample & (1 << i) else '#ffffff',
                                    outline='', tags='trace')
    reading = 'Linie centrată' if center else 'Fără linie centrată'
    canvas.itemconfigure(summary, text=f'{reading}     ·     {value.bit_count()}/8 pe negru')
    canvas.itemconfigure(hex_value, text=f'{state}   DIP 1 {"ON" if dip & 1 else "OFF"}   0x{value:02X}')


def poll():
    global fd, original, buf, retry
    now = time.monotonic()
    if fd is None and now >= retry:
        retry = now + 1
        ports = [args.port] if args.port else glob.glob('/dev/cu.usbmodem*')
        if len(ports) == 1:
            try:
                original = None
                fd = os.open(ports[0], os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
                original = termios.tcgetattr(fd)
                tty.setraw(fd)
                config = termios.tcgetattr(fd)
                config[4] = config[5] = termios.B115200
                termios.tcsetattr(fd, termios.TCSANOW, config)
                buf = b''
            except (termios.error, OSError):
                disconnect()
    if fd is not None:
        try:
            data = os.read(fd, 4096)
            if not data:
                disconnect()
            else:
                *lines, buf = (buf + data).split(b'\n')
                for line in lines:
                    packet = PACKET.search(line)
                    if packet:
                        state, dip, raw, center = packet.groups()
                        show(int(raw, 16), center == b'1', int(dip, 16), state.decode())
        except BlockingIOError:
            pass
        except OSError:
            disconnect()
    if now - last > 1.2:
        canvas.itemconfigure(status, text='Fără date recente' if fd is not None else ('Selectează placa prin --port' if len(ports) > 1 else 'USB deconectat'), fill='#ffc570')
        canvas.itemconfigure(summary, text='Se așteaptă date în repaus')
        canvas.itemconfigure(hex_value, text='')
        for rect, number, tone in cards:
            canvas.itemconfigure(rect, fill=BG)
            canvas.itemconfigure(number, text='–', fill=FG)
            canvas.itemconfigure(tone, text='')
    root.after(50, poll)


original = None
root.update_idletasks()
root.lift()
root.attributes('-topmost', True)
root.after(1800, lambda: root.attributes('-topmost', False))
root.after(0, poll)
try:
    root.mainloop()
finally:
    disconnect()
