# NXP Maze Solver

**Etapa 1 · Line follower pe FRDM-MCXN947**

Robotul citește o bară cu opt senzori la fiecare 5 ms și ajustează separat viteza roților pentru a ține linia între senzorii centrali.

[Pornire și calibrare](docs/testare.md) · [Pini și algoritm](docs/hardware.md) · [Regulament și program](docs/hackathon.md) · [Firmware](https://github.com/AceDimi2005/NXP-Maze-Solver/releases/latest)

<p align="center">
  <img src="docs/images/robot.jpg" width="610" alt="Robotul văzut din față, cu bara de senzori sub șasiu și cablul colorat conectat la shield">
</p>

## Ce am verificat

| Probă | Rezultat |
| --- | --- |
| Compilare Release | 0 erori, 0 avertismente. O copie curată a produs același binar de 11.272 de octeți. |
| Programare | LinkServer a verificat codul și datele în memoria flash a plăcii. |
| Senzori | Toate cele 8 canale au comutat între cele două suprafețe. Am păstrat [299 de citiri USB](docs/data/calibrare.csv). |
| Control | Testele pe calculator verifică pornirea, oprirea, recuperarea liniei și 65.536 de perechi de măști. |
| Traseu | Mai avem de verificat sensul fizic al roților, virajele și viteza sub sarcină. |

Versiunea curentă încearcă să treacă drept peste intersecții scurte. Alegerea ramurilor și memorarea traseului prin labirint sunt etape viitoare.

## Primul test fără motoare

1. Lasă bateria deconectată și comutatorul **DIP 1 pe OFF**. Conectează USB la MCU-Link, J17.
2. Dacă placa are deja firmware-ul, deschide monitorul pe Mac din rădăcina proiectului cu `python3 tools/live.py`. Ai nevoie de Python 3.10+ și Tkinter.
3. Glisează [linia de probă A4](output/pdf/linie-test-A4.pdf) pe sub bara de senzori. Pentru o linie neagră sub cei doi senzori centrali, caută modelul din tabel.

| Stânga · S17 | S16 | S15 | S14 | S13 | S12 | S11 | S10 · Dreapta |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0 | 0 | **1** | **1** | 0 | 0 | 0 |

În monitor, `0` reprezintă alb și `1` negru. Firmware-ul stabilește polaritatea la fiecare start. Pentru proba cu motoarele alimentate, urmează [pașii cu roțile ridicate](docs/testare.md#pornire-și-oprire).

## Compilare și încărcare

Mediul verificat a fost MCUXpresso IDE 25.6.136, SDK FRDM-MCXN947 26.09.00 și LinkServer 25.6.131 pe macOS. Pentru compilare, proiectul include sursele necesare din SDK.

```sh
git clone https://github.com/AceDimi2005/NXP-Maze-Solver.git hackaton
```

1. În MCUXpresso, importă directorul clonat prin **File → Import → Existing Projects into Workspace**. Numele intern al proiectului este `hackaton`.
2. Selectează **Release** și **Build Project**. Rezultatul este `Release/hackaton.axf`.
3. Cu DIP 1 pe OFF, programează placa prin MCU-Link. Dacă folosești LinkServer din terminal, verifică întâi placa listată. Comenzile presupun o singură placă și se rulează din directorul `hackaton`.

```sh
LinkServer probes
LinkServer flash MCXN947:FRDM-MCXN947 load Release/hackaton.axf
LinkServer flash MCXN947:FRDM-MCXN947 verify Release/hackaton.axf
```

După verificare, apasă RESET pe FRDM cu DIP 1 pe OFF pentru a relua execuția. Monitorul USB afișează `IDLE` în repaus. Dacă vezi `LOCK`, readu DIP 1 pe OFF.

## Unde găsești codul

| Fișier | Responsabilitate |
| --- | --- |
| [hackaton.c](source/hackaton.c) | Temporizare, filtrare, semnalizare și mesaje UART |
| [robot.c](source/robot.c) | GPIO, comutatoare și comanda celor două punți DRV8833 |
| [line_follower.c](source/line_follower.c) | Detectarea liniei, regulatorul PD și oprirea automată |
| [live.py](tools/live.py) și [sensors.py](tools/sensors.py) | Afișaj grafic și monitor în terminal |
| [test_line_follower.c](tests/test_line_follower.c) | Probe reproductibile pe calculator |

## Surse și licențe

[Regulamentul organizatorilor](https://docs.google.com/document/d/165Z-VcGMXJidvzmI2Dk4zI8RNZyMMqhIpbg7GG3qH3w/edit) și [ghidul kitului](https://gitfront.io/r/cristiannxp/xHvo63TFm7h4/NXP-Linefollower/) descriu evenimentul și montajul. Fotografiile provin din filmarea robotului echipei. Fișierele NXP și Arm păstrează mențiunile de copyright și licențele din antete, inclusiv [BSD-3-Clause](LICENSES/BSD-3-Clause.txt) și [Apache-2.0](LICENSES/Apache-2.0.txt).
