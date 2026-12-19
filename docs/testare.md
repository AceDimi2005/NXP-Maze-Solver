# Pornire, calibrare și teste

[Înapoi la proiect](../README.md) · [Pini și algoritm](hardware.md)

## Compilare și încărcare

Mediul verificat a fost MCUXpresso IDE 25.6.136, SDK FRDM-MCXN947 26.09.00 și LinkServer 25.6.131 pe macOS. Pentru compilare, proiectul include sursele necesare din SDK.

```sh
git clone https://github.com/AceDimi2005/NXP-Maze-Solver.git hackaton
cd hackaton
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

## Pornire și oprire

Folosește blocul albastru cu patru comutatoare de lângă mufa galbenă. Numerele sunt cele tipărite pe bloc, iar ON este marcat pe una dintre laturi.

1. Lasă comutatorul **1 pe OFF** la alimentare. Pentru verificarea senzorilor prin USB, lasă bateria deconectată.
2. Așază robotul pe o porțiune dreaptă, cu linia exact sub mijlocul barei. Pe placa FRDM, componenta roșie a LED-ului RGB clipește când firmware-ul recunoaște o linie centrată. Poate apărea galben dacă LED-ul verde este aprins.
3. La prima probă cu motoarele alimentate, ține roțile ridicate și păstrează linia sub senzori. Mută **1 pe ON**. După o secundă, robotul pornește numai dacă a văzut linia centrată în ultimele 100 ms. Verifică dacă ambele roți se învârt înainte.
4. Mută **1 pe OFF** pentru oprire. După o pornire refuzată sau o pierdere prelungită a liniei, repetă OFF → centrare → ON. Un reset cu 1 deja pe ON lasă motoarele oprite.

| Comutator | Rol |
| --- | --- |
| 1 | Pornire și oprire |
| 2 | Inversează sensul roții drepte la următorul reset |
| 3 | Rezervat de kit. Ghidul indică ON. Firmware-ul nu îl folosește pentru control |
| 4 | Inversează sensul roții stângi la următorul reset |

Pentru a corecta sensul unei roți, oprește robotul, schimbă doar poziția corespunzătoare și repornește placa cu 1 pe OFF. Testează din nou cu roțile ridicate. Ordinea motoarelor urmează cablajul din filmare, cu M1 la dreapta și M2 la stânga. Ordinea senzorilor presupune că D1 este în dreapta robotului, privind în sensul de mers.

## Citiri prin USB

Pentru afișajul grafic pe Mac, rulează `python3 tools/live.py` din directorul proiectului cu DIP 1 pe OFF. Fereastra se reconectează după întreruperi și afișează ultimele 40 de eșantioane. Folosește Python 3.10+ cu Tkinter. Dacă apar mai multe porturi, selectează explicit portul MCU-Link prin `python3 tools/live.py --port /dev/cu.usbmodemXYZ`. Înlocuiește sufixul cu cel găsit prin `ls /dev/cu.usbmodem*`. Închide fereastra înainte să folosești monitorul din terminal.

La proba în ordinea alb → negru am înregistrat `00` și apoi `FF` timp de peste 20 de secunde fiecare. Afișajul folosește 0 pentru alb și 1 pentru negru. Firmware-ul își stabilește polaritatea la fiecare pornire cu linia centrată.

Pentru varianta în terminal pe Mac, rulează din directorul proiectului cu bateria deconectată și comutatorul 1 pe OFF. Închide mai întâi orice terminal care folosește același port.

```sh
python3 tools/sensors.py
```

Treci [linia de probă A4](../output/pdf/linie-test-A4.pdf) încet pe sub toată bara și urmărește cum se deplasează grupul de biți diferiți. Monitorul arată câte intrări și-au schimbat nivelul de la deschidere. Oprește monitorul cu Ctrl+C. Pentru probă am ales o bandă de 18 mm la imprimare 100%. Dimensiunea traseului de concurs nu este precizată în documentul primit.

Pentru citire directă, deschide portul serial MCU-Link la **115200, 8N1**. În repaus se transmit patru citiri pe secundă. Câmpul `raw` reprezintă cei opt senzori în hexazecimal, cu bitul 0 în stânga. Pe o suprafață uniformă, în mod ideal apare `00` sau `ff`. Pentru cei doi senzori din mijloc peste linie apar `18` sau `e7` și `center=1`. Dacă valoarea rămâne identică pe alb și negru, verifică distanța față de suprafață și contrastul înainte de o probă cu motoarele. Ghidul indică 3–5 mm. Cere ajutorul organizatorilor dacă este necesară o intervenție asupra kitului.

## Rezultatele probei USB

[Fișierul CSV](data/calibrare.csv) conține 299 de observații consecutive cu motoarele oprite. Fiecare rând păstrează numărul eșantionului, masca brută, cei opt biți în ordinea afișajului și rezultatul testului de centrare. Citirile sunt cele raportate prin UART la aproximativ 4 Hz, după filtrare. Bucla de control internă lucrează la 200 Hz.

| Eșantioane | Observație |
| --- | --- |
| 1–82 | Toate intrările au rămas la 0 pe prima suprafață. |
| 83 | Valoarea intermediară a fost `0xC1`. |
| 84–262 | Toate intrările au rămas la 1 pe a doua suprafață. |
| 263–272 | Au apărut în ordine măștile `F8`, `F0`, `C0` și `80`. |
| 276 | Masca `C3` a indicat un grup central de patru senzori cu nivel opus fundalului. |

Rezultatele confirmă că fiecare canal a comutat. O citire centrată izolată nu validează un start și nici urmărirea în mers. Pentru a confirma orientarea, acoperă întâi doar capătul stâng al barei, apoi pe cel drept. Verifică dacă schimbarea apare la capătul corespunzător în fereastră.

## Teste pe calculator

Am testat [regulatorul](../source/line_follower.c) separat de placă. [Testele în C](../tests/test_line_follower.c) acoperă pornirea, oprirea și pierderea liniei. Pentru toate cele 65.536 de perechi posibile de citiri consecutive, verifică limitele PWM, simetria stânga–dreapta și comportamentul la inversarea polarității.

Din rădăcina proiectului, rulează

```sh
cc -std=c11 -Wall -Wextra -Werror -Isource source/line_follower.c tests/test_line_follower.c -o /tmp/hackaton-test
/tmp/hackaton-test
```

## Versiunea verificată pe placă

Compilarea Release dintr-o copie curată a proiectului a produs același binar de 11.272 de octeți, fără erori sau avertismente. LinkServer a verificat codul și datele din memoria flash. [Versiunea v0.1.0](https://github.com/AceDimi2005/NXP-Maze-Solver/releases/tag/v0.1.0) include binarul, sumele de control și foaia de probă.
