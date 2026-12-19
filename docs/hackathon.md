# UR Challenges · NXP Maze Solver Hackathon

[Proiect](../README.md) · [Regulamentul organizatorilor](https://docs.google.com/document/d/165Z-VcGMXJidvzmI2Dk4zI8RNZyMMqhIpbg7GG3qH3w/edit?usp=sharing)

Rezumatul urmărește documentul consultat pe 19 decembrie 2026. Pentru schimbări de program și clarificări, verifică documentul organizatorilor.

## Ce contează pentru echipă

- Echipa folosește kitul în configurația furnizată, fără modificări hardware. Ajustările din proiect privesc firmware-ul și instrumentele de test.
- Ridicarea kiturilor se face cu semnătură. Organizatorii distribuie bateriile LiPo în ziua hackathonului. La final se predau atât roboții, cât și bateriile.
- Fiecare membru participă și contribuie pe durata evenimentului. Absența ori lipsa evidentă de contribuție fără anunț poate duce la zero puncte la hackathon.
- Pentru nota cursului se alege formula mai avantajoasă dintre variantele în care examenul final are pondere 25% sau 50%, cu excepția menționată de organizatori pentru neparticipare.

## Programul anunțat

| Zi | Ora | Activitate |
| --- | --- | --- |
| Sâmbătă, 19 decembrie | 11:00 | Deschidere și explicarea regulilor |
| | 14:00 și 18:00 | Prânz și cină |
| | 20:00 | Încheierea programului comun. Echipele pot continua lucrul. |
| Duminică, 20 decembrie | 11:00, de confirmat | Predarea roboților și bateriilor, apoi brunch |
| | Aproximativ 12:00 | Începerea probei |
| | În jur de 15:00 | Încheierea probei, premiere și curățenie împreună |

Sălile erau în curs de confirmare. În versiunea consultată, organizatorii nu precizează lățimea liniei, cum se recunoaște sosirea sau punctajul fiecărei manevre. Banda de 18 mm din [foaia de test](../output/pdf/linie-test-A4.pdf) și timpii de recuperare sunt alegeri ale echipei pentru probe.

## Documentație tehnică

| Resursă | Utilizare |
| --- | --- |
| [Ghidul complet NXP Linefollower](https://gitfront.io/r/cristiannxp/xHvo63TFm7h4/NXP-Linefollower/) | Lista de componente, asamblarea și proiectul de referință |
| [Programarea kitului](https://gitfront.io/r/cristiannxp/xHvo63TFm7h4/NXP-Linefollower/blob/docs/programming.md) | MCUXpresso, citirea S10–S17 și controlul motoarelor |
| [Schemele shield-ului](https://gitfront.io/r/cristiannxp/xHvo63TFm7h4/NXP-Linefollower/tree/schematics/) | Pentru acest robot se folosește fișierul RevB, paginile 2, 3 și 5 |
| [Montajul robotului](https://gitfront.io/r/cristiannxp/xHvo63TFm7h4/NXP-Linefollower/blob/docs/car-assembly.md) | Poziția barei, montajul mecanic și cablurile |
| [Configurarea echipei](hardware.md) | Fotografii, GPIO, maparea motoarelor și algoritmul implementat |

Am consultat revizia `acdc6273d9f8bf9d8d010390c52373bb470f20f1` a ghidului. Descrierile M1/M2 din ghidurile de programare și de asamblare diferă. Implementarea urmează conexiunile observate în filmarea robotului RevB.
