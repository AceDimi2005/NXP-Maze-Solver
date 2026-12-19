# NXP Maze Solver

La [NXP Maze Solver Hackathon](docs/hackathon.md) lucrăm la un robot care trebuie să găsească drumul printr-un labirint de linii. În prima etapă ne ocupăm de urmărirea liniei între două intersecții.

Folosim o placă **FRDM-MCXN947**, opt senzori în față și câte un motor pentru fiecare roată din spate. Codul în C de pe placă reglează separat cele două motoare. Cu un mic program în Python putem vedea pe laptop ce citește fiecare senzor.

<img src="docs/images/robot.jpg" width="510" alt="Robotul echipei văzut din față. Bara roșie de senzori se află sub marginea șasiului.">

## Demo-uri

### Ce văd cei opt senzori

Am testat bara pe alb și pe negru, cu motoarele oprite. Toți cei opt senzori au schimbat valoarea. În animația de mai jos am redat zece secunde din [citirile înregistrate prin USB](docs/data/calibrare.csv). La citirea 265, doar cei doi senzori din dreapta mai indică negru.

![Citirile 259–298, în ordinea S17–S10. Fiecare pătrat arată nivelul unui senzor, de patru ori pe secundă.](docs/images/proba-usb.gif)

Pentru a vedea valorile în timp real pe Mac, conectează placa prin USB, lasă DIP 1 pe OFF și rulează `python3 tools/live.py`. [Ghidul de testare](docs/testare.md#citiri-prin-usb) explică și varianta din terminal.

### Cum corectăm direcția

Am rulat pe calculator același [cod de control](source/line_follower.c) pe care l-am încărcat pe placă. Am simulat o linie neagră pe alb și am păstrat fiecare poziție timp de 250 ms. Acestea sunt comenzile PWM la sfârșitul fiecărui interval.

| Unde apare linia | Roata stângă | Roata dreaptă |
| --- | ---: | ---: |
| În centru, sub S14 și S13 | 36% | 36% |
| La dreapta, sub S12 | 45% | 15% |
| La stânga, sub S15 | 15% | 45% |

Când linia ajunge sub S12, robotul trebuie să vireze spre dreapta. De aceea motorul din stânga primește comanda mai mare. Viteza reală a roților rămâne de măsurat pe traseu.

## Ce am făcut până acum

La montaj am găsit două descrieri diferite pentru M1 și M2 în ghidurile kitului. Am urmărit firele din [fotografia motoarelor](docs/images/motoare.jpg) și am configurat M1 pentru dreapta și M2 pentru stânga. Putem inversa sensul fiecărei roți din comutatoare, fără să schimbăm firele.

Pe placă, [bucla de control](source/hackaton.c) citește senzorii la fiecare 5 ms. Pentru fiecare senzor luăm valoarea care a apărut de cel puțin două ori în ultimele trei citiri. Așa evităm ca o singură citire greșită să schimbe direcția. Dacă pierdem linia într-un viraj, robotul o caută în ultima direcție cunoscută timp de cel mult 220 ms, apoi oprește motoarele.

Am încărcat firmware-ul pe placă, am verificat memoria flash și am testat senzorii prin USB.

## Ce urmează

Următoarea probă este cu roțile ridicate, ca să confirmăm sensul fiecărui motor. Apoi putem regla virajele pe traseu. Deocamdată, la o intersecție scurtă robotul încearcă să meargă drept. Alegerea drumului prin labirint urmează după testele de mers.

## Documentație

- [Compilare, încărcare pe placă și prima probă](docs/testare.md)
- [Fotografii, conexiuni și regulatorul PD](docs/hardware.md)
- [Regulamentul, programul și ghidurile kitului](docs/hackathon.md)
- [Firmware și foaia de test A4](https://github.com/AceDimi2005/NXP-Maze-Solver/releases/latest)

Fotografiile provin din filmarea echipei. Fișierele NXP și Arm păstrează licențele din antete, inclusiv [BSD-3-Clause](LICENSES/BSD-3-Clause.txt) și [Apache-2.0](LICENSES/Apache-2.0.txt).
