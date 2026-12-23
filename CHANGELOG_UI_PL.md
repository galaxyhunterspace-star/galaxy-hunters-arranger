# Galaxy Hunter — poprawki interfejsu

## Grafiki kontrolek

- Zastąpiono wygenerowane warianty przycisków, pokręteł i kapsli suwaków plikami PNG dostarczonymi przez użytkownika; zachowano ich proporcje i przezroczyste obrzeża.
- Pokrętło PAN oraz suwaki używają teraz właściwych grafik źródłowych; suwaki poziome i pionowe zachowują oddzielne obrazy.

## Nieprzezroczysty interfejs (2026-12-21)

- Ustawiono domyślną przezroczystość edytora na 0%, aby interfejs i nowe kontrolki były w pełni nieprzezroczyste.
- Starsze stany zapisane z poprzednią wartością domyślną 30% są migrowane do 0%; suwak przezroczystości nadal pozwala jawnie ustawić własną wartość.

## Grafika przycisków dopasowana do wymiarów (2026-12-21)

- Dodano oryginalne warianty grafiki przycisków w motywach ciemnym i jasnym, dopasowane do proporcji małych, transportowych, mikserowych i szerokich kontrolek.
- Podpisy przycisków umieszczono w osobnym pasie nad metalowym korpusem; zachowano działanie i stany MIDI PANIC, transportu, sekcji oraz selektorów.
- Zmieniono panoramę kanałów z suwaka na pokrętło z niebieskim znacznikiem; poziom nadal reguluje suwak-fader.

## Wyrównanie kontrolek (2026-12-21)

- Przyciski SELECT STYLE, LOAD VST INSTRUMENTS, LOAD VST DRUMS i OPTIONS mają wymiar 90×32, taki jak TEMPO SYNC.
- Tor suwaka głośności ma tę samą długość co wskaźnik LED; jego wartość jest wyświetlana pod torem, a grafika kapsla jest rysowana z pełną nieprzezroczystością.

## Motyw jasny i ciemny (2026-12-21)

- Zastąpiono trzy presety wyglądu przełącznikiem **DARK THEME / LIGHT THEME** w edytorze wtyczki.
- Oba motywy obejmują obudowę, wyświetlacze, mikser, pokrętła i suwaki, klawiaturę ekranową, znaczniki podziału oraz okno opcji skanowania VST.
- Zachowano układ, działanie kontrolek oraz przycisk **MIDI PANIC**; wybór motywu pozostaje ustawieniem edytora i nie zmienia stanu ani przetwarzania audio/MIDI.
- Wygląd jest rysowany przez JUCE i wykorzystuje oryginalne zasoby projektu; nie użyto grafiki przycisków ani paneli z komercyjnego zrzutu ekranu.
- Uzupełniono motywy o nowe, oryginalne grafiki PNG z teksturą szczotkowanego metalu dla paneli, przycisków, pokrętła i suwaków. Etykiety oraz stany kontrolek nadal są renderowane na żywo.
- Dodano do pokręteł niebieskie znaczniki LED i metalową podziałkę, a suwakom poziomym — kreski skali.
- Przełączniki otrzymały oryginalne, rasteryzowane oprawy w stylu metalowych przycisków, z zachowaniem ich dotychczasowych stanów i działania.

## Zmiany w tej rewizji

- Usunięto z interfejsu wyskakujące okno z trzema strefami.
- Klawiatura ekranowa jest stale widoczna; usunięto przełącznik SHOW/HIDE KEYBOARD.
- Usunięto z GUI kontrolki warstw `L1 ON`, `L2 ON`, `L3 ON`.
- Usunięto z GUI przyciski `VST` i selektory przypisania T1/T2/T3 należące do starego panelu warstw solowych.
- Zachowano wewnętrzne dane trzech warstw solowych i ich routing w procesorze.
- Podniesiono klawiaturę wizualnie przez przejście na niższy, skompresowany układ pionowy.
- Zmieniono początkowy rozmiar edytora z 960×416 na 960×291 px (wysokość mniejsza o ok. 30%, szerokość bez zmian).
- Ustawiono niezależne skalowanie osi X i Y, aby zachować szerokość interfejsu przy niższym oknie.

## Ważne

Kontrolki wyboru instrumentu dostępne w mikserze kanałów pozostają, ponieważ służą do przypisywania instrumentów do ścieżek. Usunięte zostały wyłącznie powielone kontrolki dawnego panelu trzech warstw.

Kompilacja nie została potwierdzona w tym środowisku: CMake nie mógł pobrać JUCE z GitHuba z powodu braku połączenia DNS. Po wgraniu zmian do repozytorium należy uruchomić GitHub Actions i sprawdzić wynik budowania VST3.

## 2026-12-19 — 4 dodatkowe ślady aranżera
- Rozszerzono mikser aranżera z 8 do 12 niezależnych śladów.
- Dodano AUX 1–AUX 4 jako cztery dodatkowe ślady z osobną regulacją głośności, panoramy, mute/solo, transpozycji i wyborem instrumentu VST.
- Rozszerzono wewnętrzną pulę śladów, obsługę MIDI, poziomów wyjściowych, ładowania instrumentów i zapisu/odczytu stanu.
- Puste kanały są widoczne jako wolne ślady, aby można było przypisać do nich instrument i ustawić mikser.
- Kanały MIDI 13–16 zachowują dotychczasowe przypisanie do pierwszych czterech śladów aranżera; kanały 9–12 otrzymują nowe, niezależne ślady AUX 1–4.


## Dynamiczny mikser MIDI (19.12.2026)
- Zastąpiono dwa przełączane widoki jednym wspólnym mikserem.
- Mikser wykrywa kanały MIDI zawierające nuty w dowolnej sekcji wczytanego stylu i pokazuje je rosnąco według numeru kanału.
- Każdy kanał MIDI ma osobny tor procesora: kanał 1–16 mapuje się odpowiednio na wewnętrzne tory 8–23, bez nakładania się kanałów.
- Trzy tory solowe L1–L3 są zawsze wyświetlane po prawej stronie ścieżek aranżera.
- Rozszerzono pulę torów procesora i kontrolki miksera do 24 pozycji (8 slotów solowych + 16 kanałów aranżera).

## Mixer and keyboard layout refinement
- Removed the floating numeric volume badge above faders to prevent doubled/overlapping digits.
- Reduced the style/variation panel footprint and widened the combined arranger/solo mixer.
- Moved the keyboard and pitch/modulation wheels upward to reduce the empty gap below the upper panel.
- Kept visible per-track Solo (S) and Mute (M) controls with explicit tooltips.
- Read MIDI Program Change metadata and channel volume (CC7) from the loaded style; CC7 initializes the corresponding arranger mixer fader. Channels without a CC7 event retain their current mixer level.
