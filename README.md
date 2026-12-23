# Om
Detta är ett Arduino uno projekt som tänder och släcker en lampa på en Arduino. Lampan styrs med en potentiometer och tänds när ADC är 800 eller mer och släcks vid 750 eller mindre, den behåller lamptillståndet (om lampan är på eller av) mellan 751 och 799.

# Verktyg
- avr-gcc 16.1.0
- Cmake
- Ninja
- g++

# Kommandon
## Bygg projekt
```sh
cmake -S . -B build -G Ninja
cmake --build build
```

## Bygg firmware
Använd UCRT64-terminalen med `bin`-mappen från [ZakKemble AVR-GCC 16.1.0 (v16.1.0-1)](https://github.com/ZakKemble/avr-gcc-build/releases/tag/v16.1.0-1) i sökvägen.
```sh
command -v avr-g++ avr-objcopy avr-size
avr-g++ --version
avr-objcopy --version
make
```

## Testning
```sh
ctest --test-dir build --output-on-failure
```

`.hex` hamnar i `build-avr` mappen och man laddar in den i Wokwi genom att klicka på skapa ett nytt Arduino Uno projekt sedan kopiera innehållet i `diagram.json` och byt ut det i Wokwis `diagram.json`, därefter klicka på F1 i Wokwi och skriv `Upload Firmware and start Simulation...` sedan välj `firmware.hex` som fil.

# Invariant och I/O-gräns
`status_` fältet så går det bara att bit 0 och bit 1 kan ha värde 1 och resten av bitarna alltid värde 0. Larmbiten kan aldrig vara på medan aktivabiten är av och skickas det in en ogiltig läsning som 1024, händer ingen uppdatering på någon av bitarna eller värderna. 1024 avvisas genom att returnera `UpdateResult::invalid` innan `status_` rörs. `status_` fältet är en privat medlem i `AlarmController` klassen och går därför inte att ändra på direkt via medlemmen.

`UnoBoard.hpp` innehåller funktioner som hanterar hårdvaran för Arduino Uno och `firmware.cpp` är filen som läser ADC och anropar klasser för att styra Arduino board:en. `firmware.cpp` skickar ett ADC-värde via en `Reading` struct till `AlarmController.update()` funktionen och uppdaterar lampan beroende på ifall alarm biten är på och att `update()` funktionen returnerade `UpdateResult::ok`. `AlarmController.hpp` och `Reading.hpp` rör inte hårdvaran och det är uppdelat så för att kunna testa det som inte rör hårdvaran utan hårdvara eftersom min PC inte har dessa Arduino chip.

# Procedurellt/OOP
Med en fri funktion för hysteresen skulle en variabel utanför funktionen komma ihåg det förra larmläget mellan anrop, medan utan en fri funktion är det bara att direkt läsa av värdena från klassen och då behövs det bara sparas i klassen. När styrningen är avaktiverad måste den som anropar funktionen ha koll på att larmet inte aktiveras. Sedan måste också anroparen avvisa värden som 1024, då den fria funktionen inte kan berätta att det är `UpdateResult::invalid`. I den fria funktionen måste även `status_` bli en vanlig variabel och vem som helst kan ändra på den och skriva vad de vill. Det som den fria funktionen skulle hjälpa till med är att testa hysteresen, det går då att titta på värdet och förra larmläget direkt och utan en fri funktion behövs det en sekvens på värderna och vad värdernas förväntade resultat är.

# Operatoröverlagring
`==` och `!=` överlagrar `Reading` structen för att det inte går att jämföra `Reading` med varandra utan det, då man får ett fel. Det gör jämförelser tydligare då man inte jämför `Reading.raw` som inte är lika tydligt som att bara jämföra `Reading` med en annan. Jag testar operatorerna genom att jämföra två lika värden och två olika värden, samt att testa om operatörerna är lika med varandra för de lika värderna och olika för de olika värderna.

# Minnesåtgång
ATmega328P har 32 KB i flash minne och 2 KB i SRAM. Flash innehåller `.data` och `.text` och har storleken `.data` (18 bytes) plus `.text` (532 bytes) som är 550 bytes. SRAM innehåller 18 bytes (`.data`). `.bss` sakans eftersom det inte finns något globala/statiska värden med noll. Det som blir över är då 2 KB (SRAM) minus 18 (`.data`), alltså 2030 bytes som används till reserv för stack/bibliotek. Det blir ingen heap då `AlarmController` är en fast storlek, inga värden växer utan det finns 2 `static constexpr` som inte kan växa i storlek och de tillhör klassen. Det som lagras i `AlarmController` är `status_` och är 1 byte i storlek.

# CMake, Make och kompilator
**Cmake:** När du kör `cmake -S . -B build -G Ninja` skapar CMake byggfiler i `build/` och Ninja bygger dessa filer.

**Make:** Make läser `Makefile` där det står vilka filer som är beroende av varandra och vilka kommandon som ska köras.

**Kompilatorn** tar en c++-fil och kompilerar det till en `.o` fil sedan `.o` filen till `.elf` som är länkningen. `avr-g++` används för Uno och `g++` används för PC-testerna.

# Simulering
I Wokwi ger potentiometern ett stabilt värde, medan en riktig sensor kan brusa och värdet kan hoppa några steg upp och ner. Det är anledningen till att det finns hysteres, som ger ett glapp mellan 750 och 800, utan det skulle LED:en kunna flimra. I simuleringen går det alltså inte att se ifall hysteresen skyddar mot brus.

# Motivering
Programmet använder tidsvillkoret som jag behöll och inte en blockerande väntan. `take_sample_tick()` funktionen kollar bara om `OCF1A` sätts var 100:e ms och returnerar false om den inte är satt direkt och loopen fortsätter. Om man använder en blockerande delay som gör att processorn står still i 100 ms och inte gör något annat, kan inte loopen inte fortsätta med att till exempel titta om ADC:n är klar. Detta följer kravet att huvudloopen ska få gå vidare mellan timerhändelser och ADC-kontroller. En blockerande väntan gör det lättare att inte behöva ställa in några register.

# Felsökt fel
- **Symptom:** Sekvensen 749 -> 750 -> 799 -> 800 -> 799 -> 751 -> 750 gav larm på vid 750, när det skulle vara av.
- **Hypotes:** Jag misstänkte att felet låg i villkoret `status_ & ~activeMask` eftersom `activeMask` är `0000 0001` och `~activeMask` inverterar bitarna, alltså alla bitar utom den aktiva biten. Så `status_ & ~activeMask` blir `status_ & 1111 1110` som blir sant när någon annan bit än den aktiva är 1.
- **Verktyg:** Körde ett testprogram som skrev ut status, aktiva masken och larm.
- **Rättning:** Villkoret blev `(status_ & activeMask) == 0` som betyder: är den aktiva biten 0?
- **Testning/reproduktion:** Testfall 2 fångar felet. För att reproducera det är bara att byta tillbaka till det gamla villkoret och köra ctest.

# Arbetsplan
Jag började med att installera avr-gcc, bygga startkoden och köra i Wokwi. Efter det började jag med att lägga till larmmasken och aktivamasken i `AlarmController.hpp`, sedan fixade jag `update()` och `set_active()` där också. Efter det la jag till operatoröverlagringen i `Reading.hpp` och skapade alla tester som behövdes. Sist byggde jag koden och skapade en bygglogg och började skriva på README.

# Källor
- Kursmaterialet
- Databladet för ATmega328P https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf
- avr-gcc 16.1.0
- Wokwi
- CMake
- Ninja
