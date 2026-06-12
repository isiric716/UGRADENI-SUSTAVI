# ESP32 sustav za upravljanje stepper motorom

## Opis projekta

Ovaj projekt koristi ESP32 za upravljanje stepper motorom.

Sustav omogućuje pomicanje motora preko web stranice. Korisnik može upisati željenu poziciju ili pomaknuti motor za određeni broj koraka.

Na sustavu se nalaze LCD ekran, Hall senzor i buzzer.

LCD prikazuje trenutno stanje sustava i poziciju motora.

Hall senzor služi za pronalazak početne (HOME) pozicije.

Buzzer daje zvučnu obavijest kada je radnja završena ili kada se pojavi greška.

## Korištene komponente

* ESP32
* Stepper motor 28BYJ-48
* ULN2003 driver
* Hall senzor
* LCD 16x2 I2C
* Buzzer
* WiFi mreža

## Funkcije sustava

* spajanje na WiFi mrežu
* automatsko traženje HOME pozicije
* pomicanje motora na zadanu poziciju
* relativno pomicanje motora
* prikaz podataka na LCD ekranu
* upravljanje preko web stranice
* zvučne obavijesti

## Pokretanje

1. U kod upisati naziv WiFi mreže i lozinku.
2. Prenijeti program na ESP32.
3. Spojiti se na istu WiFi mrežu.
4. Otvoriti IP adresu uređaja u internetskom pregledniku.
5. Upravljati motorom preko web stranice.

## Autor

Ivona Širić

