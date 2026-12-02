# Minesweeper

Žaidimas „Minesweeper“ (Variantas B, 9 užduotis), parašytas C kalba naudojant `raylib` biblioteką.

## Projekto struktūra
Programą paleiskite iš pagrindinio projekto aplanko, kad būtų pasiekiamas vėliavėlės paveikslėlis (`Assets/flag.png`):

```text
├── main.c
├── README.md
└── Assets/
    └── flag.png
```

## Reikalavimai
Projekto kompiliavimui ir paleidimui reikalingas C kompiliatorius (`clang` arba `gcc`) bei `raylib` biblioteka.

### macOS
1. Įdiekite `raylib` per Homebrew:
   ```bash
   brew install raylib
   ```
2. Kompiliavimas (Apple Silicon / Homebrew `/opt/homebrew`):
   ```bash
   clang main.c -I/opt/homebrew/include -L/opt/homebrew/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -o Minesweeper
   ```
   *(Jei naudojate Intel Mac, pakeiskite `/opt/homebrew` į `/usr/local`.)*
3. Paleidimas:
   ```bash
   ./Minesweeper
   ```

### Windows (MinGW / GCC)
1. Įdiekite `raylib` (pvz., per MSYS2 `pacman -S mingw-w64-x86_64-raylib` arba atsisiųskite paruoštus `raylib` failus).
2. Kompiliavimas:
   * Jei `raylib` įdiegta į standartinius kompiliatoriaus aplankus (pvz., MSYS2):
     ```bash
     gcc main.c -lraylib -lopengl32 -lgdi32 -lwinmm -o Minesweeper.exe
     ```
   * Jei `raylib` išskleista į atskirą aplanką (pvz., `C:/raylib`):
     ```bash
     gcc main.c -IC:/raylib/include -LC:/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -o Minesweeper.exe
     ```
3. Paleidimas:
   ```bash
   Minesweeper.exe
   ```

### Linux
1. Įdiekite `raylib` paketą (pvz., Ubuntu / Debian):
   ```bash
   sudo apt install libraylib-dev
   ```
2. Kompiliavimas:
   ```bash
   gcc main.c -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o Minesweeper
   ```
3. Paleidimas:
   ```bash
   ./Minesweeper
   ```

## Valdymas
* **Kairysis pelės mygtukas** – atidaryti langelį.
* **Dešinysis pelės mygtukas** – pažymėti / nuimti vėliavėlę.
* **R** – pradėti žaidimą iš naujo (pasibaigus partijai).
* Uždarius langą nebaigto žaidimo metu, būsena automatiškai išsaugoma į `gamesave.bin` ir užkraunama kitą kartą paleidus programą.