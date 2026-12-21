# GALAXY HUNTER — specyfikacja interfejsu LCD

## Cel projektu

Docelowy interfejs Galaxy Hunter ma być prezentowany na jednym szerokim, niskim, płaskim wyświetlaczu dotykowym LCD. Ekran ma zajmować możliwie małą wysokość nad fizyczną klawiaturą, a wszystkie funkcje mają być rozmieszczone w zwartej, czytelnej siatce. Nie należy projektować osobnego, wysokiego panelu ani dodawać fikcyjnych funkcji.

Punktem odniesienia kolorystyki jest grafika `assets/galaxy_hunter_compact_lcd_concept.png`.

## Wygląd

- Czarne, grafitowe tło ekranu.
- Cienkie czerwone i pomarańczowe obrysy oraz podświetlenia.
- Bursztynowe akcenty dla aktywnych przycisków i wartości.
- Zielone wskaźniki tylko dla stanów aktywnych.
- Smukła, techniczna typografia; małe, ale czytelne etykiety.
- Wąskie suwaki i niewielkie uchwyty; delikatne ramki i małe odstępy.
- Jeden płaski ekran dotykowy nad fizyczną klawiaturą. Pitch Bend i Modulation pozostają osobnymi kontrolerami przy klawiaturze, zgodnie z istniejącą konstrukcją projektu.

## Układ funkcji na ekranie

### 1. Sekcje aranżera

Wszystkie przyciski sekcji mają być widoczne jako osobne przyciski — bez łączenia kilku wariantów w jeden przycisk:

- INTRO A, INTRO B, INTRO C.
- MAIN A, MAIN B, MAIN C, MAIN D.
- FILL IN AA, FILL IN BB, FILL IN CC, FILL IN DD.
- BREAK.
- ENDING A, ENDING B, ENDING C.
- VAR 1–4 wybierają MAIN A–D.
- VAR 5–8 wybierają FILL IN AA–DD.
- FILL pozostaje funkcją wyzwalania przejścia fill-in zgodnie z istniejącą logiką projektu.
- START/STOP oraz DAW SYNC i BPM pozostają dostępne.

### 2. Mikser ścieżek stylu i ścieżki T1–T3

- Ścieżki T1, T2 i T3 mają być umieszczone bezpośrednio obok banku ścieżek stylu, a nie w odległej, osobnej zakładce.
- Bank stylu zachowuje maksymalnie osiem obsługiwanych kanałów aranżera, pokazywanych zgodnie z aktywnymi kanałami załadowanego stylu.
- Każdy kanał zachowuje dostępne w projekcie elementy: nazwę/rolę ścieżki, instrument lub nazwę brzmienia, głośność, panoramę, MUTE, SOLO oraz transpozycję ścieżki, jeśli jest dostępna w kodzie.
- Nie dodawać dodatkowych kanałów ani parametrów, których projekt nie obsługuje.

### 3. Trzy warstwy solowe

- Trzy warstwy solowe: L1, L2 i L3.
- Każda warstwa ma niezależne włączanie/wyłączanie, wybór instrumentu VSTi oraz przypisanie do ścieżki T1–T8.
- Ustawienia warstw solowych pozostają odrębne od kanałów akompaniamentu.

### 4. Cztery strefy klawiatury

Pasek podziału klawiatury ma pokazywać dokładnie cztery strefy:

1. LEFT — lewa ręka / akordy aranżera.
2. MAIN — pierwsza strefa solowa.
3. INST 2 — druga strefa solowa.
4. INST 3 — trzecia strefa solowa.

Granice stref mają odpowiadać istniejącym punktom podziału i być regulowane zgodnie z mechanizmem projektu. Nie dodawać piątej strefy.

### 5. Pozostałe istniejące ustawienia

W kompaktowym ekranie należy zachować dostęp do funkcji już obecnych w projekcie, w tym:

- BPM i DAW SYNC.
- Tonacja i skala, jeśli są dostępne w bieżącym widoku projektu.
- Tryby startu: START: BUTTON, SYNC START (LEFT), HOLD TO PLAY (LEFT), PLAY UNTIL STOP.
- Tryby rozpoznawania akordów: FINGERED, ONE FINGER, FULL KEYBOARD, MULTI FINGER, FINGERED BASS.
- Skanowanie instrumentów VST oraz wybór folderów VST.
- UI SCALE.
- Wyświetlanie klawiatury ekranowej i jej podziału na strefy.

## Elementy do usunięcia z głównego paska

- Nie umieszczać nad mikserem ogólnych zakładek „MIXER”, „SONG” ani „UTILITY”.
- Nie dodawać ekranów lub opcji SONG/UTILITY, jeśli nie istnieją jako rzeczywiste funkcje projektu.
- Nie pokazywać fikcyjnych regulatorów, efektów, padów, arpeggiatorów ani funkcji sprzętowych, których kod projektu nie obsługuje.

## Ważne zasady implementacji

- Projekt graficzny nie może zmieniać logiki odtwarzania MIDI, importu stylów, routingu instrumentów ani obsługi DAW.
- Zmiana układu nie może usuwać żadnej istniejącej funkcji.
- Ustawienia kanałów i warstw muszą zachować dotychczasowe powiązania z procesorem i stanem wtyczki.
- Transpozycja każdego kanału stylu powinna być niezależna w zakresie -24…+24 półtonów tylko wtedy, gdy jest zaimplementowana w procesorze; sama grafika nie może sugerować działającej funkcji bez odpowiedniej obsługi MIDI.
- Należy zachować cztery strefy klawiatury oraz trzy niezależne warstwy solowe.
- Docelowy build VST3/Standalone należy zweryfikować w GitHub Actions na Windows z JUCE 8.0.4. Nie oznaczać wydania jako przetestowanego, dopóki workflow i testy MIDI/audio nie zakończą się powodzeniem.

## Grafika referencyjna

![Galaxy Hunter — kompaktowy ekran LCD](assets/galaxy_hunter_compact_lcd_concept.png)

Grafika jest koncepcją wizualną i punktem odniesienia dla układu oraz kolorystyki, a nie zrzutem działającego interfejsu.
