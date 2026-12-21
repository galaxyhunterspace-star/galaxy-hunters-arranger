# Notatki do implementacji — Galaxy Hunter

Ten pakiet zawiera istniejący projekt źródłowy JUCE oraz specyfikację docelowego interfejsu LCD.

## Najważniejsze uwagi użytkownika

1. Ekran ma być jednym dużym, płaskim, szerokim i niskim wyświetlaczem dotykowym.
2. Zachować kolorystykę ostatniej grafiki: czerń/grafit, czerwone i pomarańczowe linie HUD, bursztynowe akcenty i oszczędne zielone wskaźniki.
3. Ścieżki T1–T3 mają znajdować się bezpośrednio obok wszystkich ścieżek stylu.
4. INTRO A, INTRO B i INTRO C mają być osobnymi przyciskami.
5. MAIN A–D mają być osobnymi przyciskami.
6. FILL IN AA, BB, CC i DD mają być osobnymi przyciskami.
7. ENDING A, B i C mają być osobnymi przyciskami; BREAK również osobno.
8. Strefy klawiatury mają być dokładnie cztery: LEFT oraz trzy strefy solowe MAIN, INST 2 i INST 3.
9. Warstwy solowe L1, L2 i L3 muszą pozostać niezależne.
10. Usunąć z głównego paska nad mikserem etykiety/zakładki MIXER, SONG i UTILITY. Nie dodawać funkcji, których nie ma w projekcie.
11. Zachować istniejące funkcje BPM, DAW SYNC, trybów startu, rozpoznawania akordów, skanowania VST i UI SCALE.
12. Zachować działanie procesora MIDI i istniejące powiązania kontrolek.

## Zawartość

- `Source/` — kod źródłowy projektu.
- `CMakeLists.txt` — konfiguracja CMake/JUCE.
- `.github/workflows/build.yml` — workflow budowania Windows.
- `GALAXY_HUNTER_LCD_SPEC_PL.md` — szczegółowa specyfikacja interfejsu.
- `assets/galaxy_hunter_compact_lcd_concept.png` — ostatnia grafika koncepcyjna.

## Status

To jest pakiet źródłowy z dokumentacją i grafiką referencyjną. Kod źródłowy został dołączony z archiwum wejściowego; nie należy traktować samej grafiki ani specyfikacji jako dowodu, że nowy układ GUI został już zaimplementowany. Pełny build JUCE i testy w DAW są nadal wymagane.
