# Montajul RevB și controlul direcției

[Proiect](../README.md) · [Probe](testare.md) · [Documentația kitului](hackathon.md)

Placa FRDM-MCXN947 rulează aplicația pe nucleul CM33_0 la 150 MHz. Shield-ul NXP Cup 2026 RevB conectează bara frontală prin J8 și comandă două motoare cu reductor prin două punți DRV8833. În fotografie, bara de senzori este spre partea de sus, iar bornele motoarelor sunt jos.

<p align="center"><img src="images/shield.jpg" width="650" alt="Shield RevB, mufa J8 ocupată, blocul albastru DIP și cele două borne verzi"></p>

## Bara de senzori

![Cei opt senzori de reflexie văzuți de sub robot](images/senzori.jpg)

Comparatoarele LM339 livrează opt niveluri digitale. Pragul pentru J8 este comun și ține de circuitul de pe shield. Din software putem citi biții și recunoaște polaritatea. Nu avem valori analogice individuale pentru a modifica pragul fiecărui senzor.

| Poziție în monitor, de la stânga | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Canal | S17 | S16 | S15 | S14 | S13 | S12 | S11 | S10 |
| GPIO | P3_16 | P4_13 | P3_20 | P1_21 | P3_18 | P3_17 | P3_19 | P3_21 |
| Bit în `raw` | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| Pondere | −7 | −5 | −3 | −1 | +1 | +3 | +5 | +7 |

Ordinea este cea implementată în [robot_sensors](../source/robot.c), privind în sensul de mers. Fotografia arată bara de dedesubt. Pentru a evita confuzia între orientarea fotografiei și direcția de mers, verifică separat fiecare capăt în monitor.

## Motoare și comutatoare

![Cablajul roților văzut din spate, cu firele roșii și negre urmărite până la bornele verzi](images/motoare.jpg)

Cablajul din filmare indică M1 la roata dreaptă și M2 la cea stângă. Privind din spate, la ambele borne verzi se vede firul negru în stânga și cel roșu în dreapta. Firele merg la motoare. Puntea poate inversa polaritatea între cele două ieșiri. Sensul de mers se confirmă cu roțile ridicate.

| Roată | Bornă | PWM implicit | PWM inversat | Selectare la reset |
| --- | --- | --- | --- | --- |
| Dreapta | M1 / J11 | P0_25 · MAT1 | P0_24 · MAT0 | DIP 2 |
| Stânga | M2 / J12 | P0_26 · MAT2 | P0_27 · MAT3 | DIP 4 |

CTIMER0 generează PWM la 1 kHz. Intrarea opusă fiecărui canal PWM rămâne la 0. La oprire ambele ieșiri de comandă sunt la 0, astfel încât roțile se pot deplasa din inerție. P0_27 comandă și LED-ul verde. Evită inițializarea globală a LED-urilor în firmware.

Pozițiile 1, 2, 3 și 4 de pe blocul albastru corespund în cod pinilor P2_5, P2_4, P2_7 și P2_6. DIP 1 comandă pornirea și oprirea. Ghidul rezervă poziția 3 și indică ON. Verifică pozițiile împreună cu organizatorii dacă marcajele diferă.

## Cum alege robotul viteza

La fiecare 5 ms, programul ia pentru fiecare bit valoarea majoritară din ultimele trei citiri. La pornire, cere un grup continuu printre cei patru senzori centrali, care să includă S14 sau S13. Nivelul de la margine devine fundalul.

Regulatorul din [line_follower.c](../source/line_follower.c) calculează media întreagă a ponderilor senzorilor de pe linie. O eroare pozitivă înseamnă că linia este la dreapta. Robotul mărește comanda roții stângi și o reduce pe cea a roții drepte.

```text
derivata = (2 × derivata_anterioară + 9 × variația_erorii) / 3
corecție = 5 × eroare + derivata
bază     = 36 − 2 × |eroare|
stânga   = limitare(bază + corecție, 0, 55)
dreapta  = limitare(bază − corecție, 0, 55)
```

Cu linia stabilă pe S14 și S13, eroarea și derivata sunt zero. Fiecare roată primește 36% PWM. Cu linia stabilă doar pe S12, eroarea este +3, baza este 30%, iar comenzile sunt 45% stânga și 15% dreapta. Procentele reprezintă comenzi PWM. Viteza reală depinde de motor și de sarcină.

| Situație | Comportament |
| --- | --- |
| Linia dispare | Menține 26% pe ambele roți până la 30 ms. Apoi caută spre ultima eroare laterală sau se oprește dacă eroarea fusese zero. |
| Pierdere continuă | La 220 ms oprește ambele motoare și așteaptă un nou ciclu OFF → ON. |
| Cel puțin șase senzori activi | Continuă drept la 26% până la limita de 110 ms, apoi oprește. |

Aceste valori sunt punctul de plecare pentru teste. Limitele de timp folosesc același contor când zona lată și pierderea liniei alternează.
