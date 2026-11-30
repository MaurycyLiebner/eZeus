# Improvement feature 01: Płynny ruch i przewijanie

Status: zaimplementowane (fazy 0–4, 5a, 6). Nie zrobione: 5b (ślad ruchu przy wysokich prędkościach) i bezwładność środkowego przycisku. Szczegóły w sekcji 10.
Zakres: `emainwindow.cpp`, `widgets/egamewidget*.cpp`, `characters/echaracter.*`, `missiles/emissile.*`, `engine/egameboard.*`, `esettings.*`, `widgets/esettingsmenu.cpp`, nowe `eframeclock.*`

## 1. Cel

Gra ma wyglądać płynnie na współczesnych monitorach (60/120/144 Hz):

- postacie, wozy, statki i pociski poruszają się płynnie, a nie skokami co 50 ms,
- przewijanie mapy (krawędź ekranu, strzałki, środkowy przycisk) jest płynne i niezależne od FPS,
- skoki kamery (zakładki, „pokaż miejsce zdarzenia”) mogą być animowane.

Ograniczenia:

- **Symulacja nie może się zmienić.** Te same ticki, te same wartości `by`, ten sam format zapisu. To zmiana wyłącznie warstwy prezentacji.
- **Tryb klasyczny ma zostać.** Jedno ustawienie przywraca dokładnie obecne zachowanie (A/B i fallback na słabszym sprzęcie).
- Diff w dużych plikach (`egamewidgetpaint.cpp`, ~3900 linii) ma być mały, żeby dało się go zaproponować upstreamowi (`MaurycyLiebner/eZeus`).

Poza zakresem: płynny zoom (rozmiary kafli to osobne zestawy tekstur `s15/s30/s45/s60`), interpolacja klatek animacji sprite'ów (sprite'y są dyskretne z natury), shadery i efekty.

## 2. Stan obecny (analiza)

### 2.1 Pętla główna: sztywne 20 FPS, jeden krok symulacji na klatkę

`emainwindow.cpp:567-722` (`eMainWindow::exec`):

- `const double fpsClamp = 20;` (`:568`), a po `SDL_RenderPresent` jest `sleep_for` do 50 ms (`:709-713`),
- vsync wyłączony (`emainwindow.cpp:57-58`, `SDL_RENDERER_PRESENTVSYNC` zakomentowane),
- przy minimalizacji pętla blokuje się na `SDL_WaitEvent` (`:587`).

### 2.2 Symulacja jest wywoływana z `paintEvent`

`widgets/egamewidgetpaint.cpp:316-416` (`eGameWidget::paintEvent`). Przed rysowaniem w każdej klatce dzieje się:

| Linia | Co | Charakter |
|---|---|---|
| `:337-341` | trzęsienie ziemi: losowo zmienia `mDX/mDY` (kamera „dryfuje”) | logika/efekt |
| `:368-369` | `mFrame++`, `mRotateFrame++` | zegar animacji |
| `:370-380` | wygaszanie tipów po `fLastFrame` | zegar UI |
| `:381` | `mBoard->incFrame()`: zegar animacji budynków (`eBuilding::textureTime()` = `mFrameShift + board.frame()`, `buildings/ebuilding.cpp:2411`) | zegar animacji |
| `:383-405` | krok symulacji: `mBoard->incTime(mSpeed)`; przy max prędkości 5 iteracji z `waitUntilFinished()` | **symulacja** |
| `:407-416` | edge scroll: ±35 px na klatkę | kamera |

Prędkości gry: `sSpeeds[] = {2, 10, 25, 50, 100, 100}` (`widgets/egamewidget.h:301`), domyślnie `mSpeedId = 1` (10).

### 2.3 Ruch postaci

- Pozycja to kafel plus lokalne `double mX, mY` w zakresie [0,1] (`characters/echaracter.h:116-119`). `absX()/absY()` = kafel + offset.
- Ruch: `eMoveAction::moveBy(c->speed()*0.005*by)` (`characters/actions/emoveaction.cpp:90, 119-140`). Przy zmianie kafla `moveToTargetTile()` robi `changeTile()` i ustawia offset na krawędź nowego kafla.
- Postacie i pociski aktualizuje `eGameBoard::incTime` w wątku głównym (`engine/egameboard.cpp:2430-2451`). `mSoldiers` jest podzbiorem `mCharacters`.
- Teleporty istnieją, np. `eActionWithComeback` robi `changeTile(mStartTile)` + `setX(0.5)` (`characters/actions/eactionwithcomeback.cpp:124-126`).

Przesunięcie na jeden tick (kafel = 60 px szerokości przy `s30`):

| Prędkość gry (`by`) | Postać, speed=1 | Pocisk, speed=1 (`0.025*speed*by`) |
|---|---|---|
| 2 | 0.01 kafla | 0.05 kafla |
| 10 (domyślna) | 0.05 kafla (~3 px) | 0.25 kafla |
| 50 | 0.25 kafla (~15 px) | 1.25 kafla |
| 100 ×5 iteracji (max) | 2.5 kafla na klatkę | 12.5 kafla |

Przy domyślnej prędkości ruch jest „ząbkowany” głównie przez 20 Hz. Przy wyższych prędkościach skoki są wprost widoczne.

### 2.4 Rysowanie postaci i pocisków

- `drawCharacters` (`widgets/egamewidgetpaint.cpp:1193-1367`): czyta `c->x()`, `c->y()` (`:1248-1249`), przelicza je na układ obrócony (4 kierunki), dodaje korektę wysokości od sąsiednich kafli (`:1265-1323`), rysuje główną i dodatkową teksturę (`:1324-1362`). Postać jest rysowana w kolejce swojego **bieżącego** kafla (painter's algorithm).
- Pociski: `m->x()`, `m->y()`, `m->height()` (`:1474-1493`). Fale/lawa/pył osobno (`:1497+`).

### 2.5 Kamera

- `int mDX, mDY` (`widgets/egamewidget.h:322-323`), setery `setDX/setDY` z `clampViewBox()`, `updateMinimap()` i korektą `mPressedX/Y` (`widgets/egamewidget.cpp:2217-2251`).
- Strzałki: ±35 px na zdarzenie `keyPress` (`widgets/egamewidget.cpp:1793-1800`), czyli zależne od autorepeatu systemu (opóźnienie ~500 ms, potem skoki).
- Środkowy przycisk: bezpośrednie przesunięcie o delta myszy (`widgets/egamewidget.cpp:2024-2031`). To już jest „płynne”.
- Krawędź: `mHoverX == 0 / width()-1` (`widgets/egamewidgetpaint.cpp:407-416`). Wada: po wyjściu kursora z okna `mHoverX` zostaje na 0 i mapa przewija się dalej.
- Skoki: `viewFraction()` (minimapa, `widgets/egamewidget.cpp:618-628`), `viewTile()`, zakładki, zmiana rozmiaru kafla (`:2330-2352`).

### 2.6 Inne liczniki „per klatka” (rozjadą się po podniesieniu FPS)

| Miejsce | Użycie | Skutek przy 60 FPS bez poprawki |
|---|---|---|
| `eGameWidget::mFrame` | animacja terenu/wody (`painter.getTexture(mFrame)`, `:520, :533`), spawnery, `mFrame/5`, `mFrame/4`, czas życia tipów | 3× szybsza animacja wody, tipy znikają 3× szybciej |
| `eGameWidget::mRotateFrame` | rotacja elementów hipodromu (`gRotateFrames = 150`) | 3× szybciej |
| `eGameBoard::mFrame` (`incFrame`) | animacje **wszystkich budynków** | 3× szybciej |
| `widgets/eworldmapwidget.cpp:174` `mFrame++` | animacje mapy świata | 3× szybciej |
| `widgets/eenlistforcesdialog.cpp:777` `mFrame++` | czas życia tipów | 3× krócej |
| `widgets/eactionlistwidget.cpp:32` `mUpdateCounter` | throttling sprawdzania stanu | 3× większy koszt CPU |
| `widgets/eminimap.cpp:86` `mTime++` | throttling odświeżania minimapy | 3× większy koszt CPU |

Wniosek: **nie wystarczy usunąć limitu 20 FPS.** Trzeba oddzielić zegar logiki (20 Hz) od zegara renderowania.

## 3. Architektura rozwiązania

Klasyczny wzorzec *fixed timestep + render interpolation*:

```
            realny czas
 ──────────────────────────────────────────────▶
 logika:   |  krok  |  krok  |  krok  |      (stałe 50 ms = 20 Hz, jak dziś)
 render:   | | | | | | | | | | | | | | |     (vsync: 60/120/144 Hz)
                            ▲
           pozycja = lerp(prev, cur, alpha), alpha = akumulator / 50 ms
```

1. **`eFrameClock`** (nowy moduł) mierzy realny czas klatki i mówi, ile kroków logiki (0..N) przypada na tę klatkę oraz jakie jest `alpha` ∈ [0,1].
2. **`eGameWidget::logicStep()`**: wszystko, co dziś jest „logiką per klatka” w `paintEvent`, wykonywane `eFrameClock::logicSteps()` razy. Zegary animacji (`mFrame`, `board.frame()`) dalej tykają 20 razy na sekundę, więc tempo animacji i symulacji jest identyczne jak dziś.
3. **Snapshot pozycji**: przed każdym krokiem symulacji plansza zapamiętuje `prev` dla postaci i pocisków. Renderer rysuje `lerp(prev, cur, alpha)`.
4. **Kamera zmiennoprzecinkowa** aktualizowana co klatkę renderu z prędkością w px/s.

Koszt: obraz jest opóźniony o maksymalnie jeden tick (≤50 ms) względem symulacji. To standard tej techniki i jest niezauważalne. Wejście (kliknięcia, budowanie) działa bez zmian.

## 4. Plan implementacji (fazy)

Każda faza kończy się działającą grą i osobnym commitem. Tryb klasyczny jest dostępny od fazy 1.

### Faza 0: Pomiar bazowy (S)

1. Włączyć licznik FPS bez rekompilacji: `showFPS` (`emainwindow.cpp:567`) z `const bool` zamienić na zmienną sterowaną env `EZEUS_SHOW_FPS=1` albo klawiszem debug.
2. Rozszerzyć overlay o czas renderu (ms), czas logiki (ms) i liczbę kroków logiki na sekundę.
3. Zmierzyć **czas samego `paint`** na dużej mapie (pełny widok miasta, `s30` i `s60`, dużo walkerów). To decyduje, czy 60 FPS jest realne na SDL_Renderer. Zapisać wyniki w tym dokumencie (sekcja 8).

### Faza 1: `eFrameClock` + nowa pętla główna (M)

**Nowe pliki** `eframeclock.h/.cpp` (katalog główny, obok `emainwindow.*`). Dodać je do **obu** systemów budowania: `CMakeLists.txt` (`add_executable(eZeus ...)`) i `eZeus.pro` (`SOURCES`/`HEADERS`).

```cpp
class eFrameClock {
public:
    static constexpr double sStepMs = 50.0; // 20 Hz: tempo logiki jak w oryginale
    static constexpr int sMaxSteps = 3;      // ochrona przed "spiralą śmierci"

    static void setSmooth(const bool s);     // false = tryb klasyczny
    static bool smooth();

    static void reset();                     // np. po przywróceniu okna
    static void beginFrame();                // raz na klatkę, na początku pętli

    static int logicSteps();                 // kroki logiki w tej klatce
    static double alpha();                   // [0,1], 1.0 w trybie klasycznym
    static double frameDtMs();               // realny dt klatki (do kamery), max 100 ms
};
```

Algorytm `beginFrame()` (tryb płynny):

```
dt = min(now - last, 250 ms); last = now
acc += dt
steps = floor(acc / sStepMs)
if steps > sMaxSteps: steps = sMaxSteps; acc = fmod(acc, sStepMs)   // gubimy zaległość, gra zwalnia jak dziś
else acc -= steps * sStepMs
alpha = clamp(acc / sStepMs, 0, 1)
```

W trybie klasycznym: `steps = 1`, `alpha = 1.0`, a pętla dalej śpi do 50 ms. To zachowanie 1:1 z obecnym.

**Zmiany w `eMainWindow`**:

- `initialize()` (`emainwindow.cpp:57-59`): renderer tworzony z `SDL_RENDERER_PRESENTVSYNC`, gdy ustawienie vsync jest włączone. Zmiana w locie przez `SDL_RenderSetVSync()` (SDL ≥ 2.0.18; CMake przypina `release-2.32.10`, Homebrew ma `sdl2-compat 2.32.x`, więc OK).
- `exec()` (`:567-722`):
  - na początku iteracji `eFrameClock::beginFrame()`,
  - usunąć sztywne `fpsClamp = 20`. Zamiast tego: tryb klasyczny ma sleep do 50 ms; tryb płynny z vsync nie śpi; tryb płynny bez vsync śpi do `1000/fpsLimit` (jeśli limit ustawiony),
  - po wyjściu z `SDL_WaitEvent` (minimalizacja, `:587-591`) wywołać `eFrameClock::reset()`, żeby nie było „nadrabiania” czasu minimalizacji.

### Faza 2: Rozdzielenie logiki i renderowania w `eGameWidget` (M)

1. Wydzielić z `paintEvent` (`egamewidgetpaint.cpp:337-405`) metodę `bool eGameWidget::logicStep()` (zwraca `false`, gdy epizod przegrany i trzeba przerwać rysowanie, czyli obecne `return` z `:396`). Do `logicStep()` trafia:
   - generowanie przesunięcia trzęsienia ziemi (patrz faza 4),
   - `mFrame++`, `mRotateFrame++`, wygaszanie tipów (`:368-380`),
   - `mBoard->incFrame()` (`:381`),
   - **`mBoard->snapshotRenderPositions()`** (nowe, faza 3), wywoływane zawsze, także w pauzie (wtedy `prev == cur` i nic nie „pływa”),
   - pętla symulacji `:383-405` bez zmian (łącznie z 5 iteracjami i `waitUntilFinished()` przy max prędkości; snapshot tylko raz, przed pierwszą iteracją).
2. W `paintEvent` zostaje (raz na klatkę renderu):
   - obsługa `mUpdateViewedTileScheduled` (`:317-336`), widoczność menu armii (`:342-367`),
   - `for(int i = 0; i < eFrameClock::logicSteps(); i++) if(!logicStep()) return;`
   - edge scroll `:407-416`: w fazie 2 przenieść **do `logicStep()`** (35 px na krok, tempo jak dziś). W fazie 4 zastąpić go wywołaniem `updateCamera(eFrameClock::frameDtMs())` w `paintEvent`. Gdyby został w `paintEvent` bez zmian, przy 60 FPS przewijałby 3× szybciej,
   - całe rysowanie bez zmian.
3. Pozostałe liczniki z tabeli 2.6:
   - `eworldmapwidget.cpp:174`, `eenlistforcesdialog.cpp:777`: `mFrame++` zamienić na `mFrame += eFrameClock::logicSteps();`,
   - `eactionlistwidget.cpp:32`, `eminimap.cpp:86`: liczyć kroki logiki, nie klatki. Uwaga: `mTime % period == 0` przy przyrostach >1 może przeskoczyć wartość, więc zamienić na akumulator (`if((mTime += steps) >= period) { mTime -= period; ... }`).
4. Audyt pozostałych miejsc. Przed zamknięciem fazy wykonać:
   ```
   grep -rnE "(m[A-Z][A-Za-z]*(Time|Frame|Counter|Tick|Step)[A-Za-z]*)\s*(\+\+|\+=)" --include='*.cpp' widgets *.cpp
   grep -rn "Frame++\|frame++" --include='*.cpp' .
   ```
   Każde trafienie w `paintEvent` sklasyfikować jako „zegar animacji” (przenieść na kroki logiki) albo „per klatka OK”.

**Kryterium fazy 2**: przy włączonym trybie płynnym i np. 60 FPS tempo gry, animacje budynków, wody i hipodromu oraz czas życia tipów są identyczne jak w trybie klasycznym (porównanie stoperem i nagraniem).

### Faza 3: Interpolacja pozycji postaci i pocisków (M)

**`characters/echaracter.h/.cpp`**: pola tylko do renderu, **niezapisywane** w `read/write`:

```cpp
public:
    void snapshotRenderPos(const int snapshotId);
    // Zwraca interpolowaną pozycję absolutną (w układzie planszy, przed obrotem).
    void renderAbsPos(const double alpha, const int snapshotId,
                      const double teleportDist,
                      double& ax, double& ay) const;
private:
    double mPrevAbsX = 0;
    double mPrevAbsY = 0;
    int mPrevSnapshotId = -1;
```

Reguły `renderAbsPos`:

- `mTile == nullptr` albo `mPrevSnapshotId != snapshotId` (postać powstała po snapshocie): zwróć `absX()/absY()` bez interpolacji,
- `|cur - prev| > teleportDist`: teleport (np. powrót w `eActionWithComeback`), zwróć bieżącą,
- w pozostałych przypadkach `prev + (cur - prev) * alpha`.

`teleportDist` liczy widget raz na klatkę: `1.0 + 2.0 * 0.005 * maxCharSpeed * mSpeed * iMax`, gdzie `iMax` to liczba iteracji na krok (1 albo 5). Przy prędkościach, gdzie to przekracza ~1.5 kafla, i tak działa reguła z fazy 5.

**`engine/egameboard.h/.cpp`**:

```cpp
void snapshotRenderPositions();   // ++mRenderSnapshotId; dla mCharacters i mMissiles: snapshotRenderPos(id)
int renderSnapshotId() const { return mRenderSnapshotId; }
```

Iteracja po `mCharacters` (zawiera żołnierzy) i `mMissiles`, analogicznie do `engine/egameboard.cpp:2430-2451`.

**`missiles/emissile.h/.cpp`**: to samo dla `globalX()/globalY()/height()` (`prevGX, prevGY, prevH, prevSnapshotId`).

**`widgets/egamewidgetpaint.cpp`**:

- na początku `paintEvent` (po krokach logiki): `const double alpha = eFrameClock::alpha(); const int snapId = mBoard->renderSnapshotId();`,
- `drawCharacters`, `:1248-1249`. Jedyna zmiana w obliczeniach:
  ```cpp
  double ax, ay;
  c->renderAbsPos(alpha, snapId, teleportDist, ax, ay);
  const double cx = ax - tx;   // offset względem BIEŻĄCEGO kafla, może lekko wyjść poza [0,1]
  const double cy = ay - ty;
  ```
  Reszta (obrót, korekta wysokości, tekstura główna i dodatkowa, hover) zostaje bez zmian. Interpolacja odbywa się w układzie planszy **przed** obrotem, więc działa dla wszystkich 4 kierunków. W korekcie wysokości (`:1274-1322`) mnożniki `mult` ograniczyć do [0,1] (`std::clamp`), bo `cx/cy` mogą wyjść odrobinę poza zakres,
- pociski, `:1474-1476`: analogicznie interpolowane `mx`, `my`, `h`.
- Przed zamknięciem fazy: `grep -n "absX()\|absY()\|->x()\|->y()" widgets/egamewidgetpaint.cpp` i sprawdzić, czy nie ma innych miejsc rysujących postać lub pocisk z pozycji (paski, zaznaczenia, sztandary żołnierzy, ikony). Wszystkie wizualne pozycje mają brać tę samą interpolowaną wartość, logika (klik, zaznaczenie) zostaje na bieżącej.

Kolejność rysowania: postać nadal rysuje się w kolejce swojego bieżącego kafla. Przy domyślnej prędkości różnica prev/cur to ~0.05 kafla, więc artefakty przesłaniania są niewidoczne. Przy wysokich prędkościach patrz faza 5.

### Faza 4: Płynna kamera (M)

**Stan kamery** w `eGameWidget`: `double mCamX, mCamY` (prawda), `int mDX, mDY = lround(mCam*)` (do rysowania; wszystkie warstwy muszą używać tej samej zaokrąglonej wartości, inaczej pojawią się szczeliny między kaflami a postaciami).

- `setDX/setDY` zostają (wszyscy obecni wołający działają), ale ustawiają też `mCamX/mCamY`. Nowe `scrollBy(double dx, double dy)`.
- `clampViewBox()` (`widgets/egamewidget.cpp:2235`) clampuje `mCam*`, potem zaokrągla.
- `updateMinimap()` jest wołane przy każdym `setDX/DY`. Przy 60+ FPS przewijania sprawdzić koszt (faza 0). W razie potrzeby wołać raz na klatkę.

**`updateCamera(dtMs)`**, raz na klatkę renderu:

1. **Krawędź ekranu**: prędkość docelowa `v = 700 px/s` (odpowiada dzisiejszym 35 px × 20 FPS) × `resolution().multiplier()`, rozpędzanie ~150 ms (ease-in), wyhamowanie ~100 ms. Aktywne tylko gdy okno ma fokus myszy (`SDL_GetWindowFlags(window) & SDL_WINDOW_MOUSE_FOCUS`). Naprawia to obecny błąd przewijania po wyjściu kursora z okna.
2. **Strzałki**: stan klawiszy z `SDL_GetKeyboardState()` zamiast autorepeatu, ta sama prędkość i rampa co krawędź. Tylko gdy `eGameWidget` jest aktywnym widgetem okna, nie ma otwartego dialogu lub msgboxa i `!SDL_IsTextInputActive()`. Obecny handler (`widgets/egamewidget.cpp:1793-1800`) dalej konsumuje strzałki (`return true`), ale już nie przesuwa kamery.
3. **Środkowy przycisk**: bez zmian (bezpośrednie mapowanie). Opcjonalnie bezwładność po puszczeniu: prędkość z ostatnich ~80 ms ruchu, wygaszanie wykładnicze (`v *= exp(-dt/120ms)`), stop poniżej 20 px/s. Za osobnym przełącznikiem w kodzie, domyślnie wyłączone do czasu testów.
4. **Animowane skoki**: `panTo(targetDX, targetDY, 250 ms, easeOutCubic)` dla `viewTile()`, zakładek i „pokaż zdarzenie”. **Minimapa zostaje natychmiastowa**, bo `viewFraction()` jest wołane ciągle podczas przeciągania. Jeśli dystans > 3 szerokości ekranu: skok natychmiastowy. Każde ręczne przewinięcie przerywa animację.
5. **Trzęsienie ziemi** (`egamewidgetpaint.cpp:337-341`): zamiast modyfikować `mDX/mDY` (kamera dziś trwale dryfuje), w `logicStep()` losować `mShakeX/Y ∈ [-5,5]`, a w rysowaniu użyć `p.translate(mDX + mShakeX, mDY + mShakeY)`. Częstotliwość wstrząsów zostaje 20 Hz. Świadoma zmiana zachowania: kamera po trzęsieniu wraca na miejsce.
6. **Zmiana rozmiaru kafla** (`setTileSize`, `:2330-2352`): bez animacji, wyzerować prędkość kamery i przerwać `panTo`.

### Faza 5: Wysokie prędkości gry (S, opcjonalnie M)

Przy `by = 50/100` (i 5 iteracjach) przesunięcie na krok to 0.25–2.5 kafla. Liniowa interpolacja ścina wtedy zakręty (postać „przechodzi” przez narożnik budynku), a kolejność rysowania względem kafli się rozjeżdża.

- **5a (rekomendowane na start, S)**: interpolacja postaci aktywna tylko dla `mSpeedId <= 2` (prędkości 2/10/25). Przy wyższych `alpha = 1` dla postaci. Kamera i pozostałe płynne elementy działają zawsze. To „fast forward”, więc płynność ma tam mniejsze znaczenie.
- **5b (jeśli 5a nie wystarczy, M)**: ślad ruchu. W `eMoveAction::moveBy` (przy dojściu do celu, `emoveaction.cpp:133-134`) dopisywać punkt (środek kafla lub krawędź) do małego bufora `eCharacter::mRenderTrail` (czyszczonego przy snapshocie). Renderer interpoluje po łamanej `prev → punkty → cur` proporcjonalnie do długości łuku. Wymaga też wyboru kafla do kolejki rysowania według pozycji interpolowanej, czyli większej ingerencji w pętlę rysowania. Dlatego robić to dopiero po 5a i testach.

### Faza 6: Ustawienia i UI (S)

**`esettings.h/.cpp`**: nowe pola

| Pole | Klucz w `settings.txt` | Domyślnie | Znaczenie |
|---|---|---|---|
| `bool fSmoothMotion` | `smooth_motion` | `true` | `false` = tryb klasyczny (20 FPS, bez interpolacji, stary scroll) |
| `bool fVSync` | `vsync` | `true` | synchronizacja pionowa |
| `int fFpsLimit` | `fps_limit` | `0` | 0 = bez limitu (vsync decyduje), inaczej 30/60/120/144 |

Uwaga: obecne `eSettings::read()` traktuje brakujący klucz jako `false` (`settings["x"] == "true"`). Dla nowych kluczy sprawdzać obecność (`settings.count(...)`), żeby stare `settings.txt` dostały wartości domyślne, a nie wszystko wyłączone.

**`widgets/esettingsmenu.cpp`**: przyciski przełączające (wzorzec jak przycisk fullscreen, `:139-156`). Teksty: nowe klucze w `text/language.txt` (`smooth_motion`, `classic_motion`, `vsync_on`, `vsync_off`, `fps_limit`). Plik trafia do zainstalowanych danych jako `<game>/eZeus/Text/language.txt`, więc po zmianie trzeba go tam skopiować. `eLanguage::text()` zwraca pusty string dla brakującego klucza, więc w menu dodać fallback na angielski tekst.

Zastosowanie: `eMainWindow` po zmianie ustawień (tam, gdzie dziś `setFullscreen`, `emainwindow.cpp:403`) wywołuje `eFrameClock::setSmooth()` i `SDL_RenderSetVSync()`.

## 5. Zmiany w plikach (podsumowanie)

| Plik | Zmiana |
|---|---|
| `eframeclock.h/.cpp` (nowe) | zegar klatek; **dodać do `CMakeLists.txt` i `eZeus.pro`** |
| `emainwindow.cpp` | vsync, nowa pętla bez sztywnych 20 FPS, reset zegara po minimalizacji, overlay FPS, zastosowanie ustawień |
| `widgets/egamewidget.h/.cpp` | `logicStep()`, kamera `double`, `updateCamera()`, `panTo()`, shake offset, strzałki przez stan klawiatury |
| `widgets/egamewidgetpaint.cpp` | wywołanie kroków logiki, interpolacja w `drawCharacters` i przy pociskach, translate z shake |
| `characters/echaracter.h/.cpp` | `snapshotRenderPos()`, `renderAbsPos()` (bez zmian w zapisie) |
| `missiles/emissile.h/.cpp` | to samo dla pocisków |
| `engine/egameboard.h/.cpp` | `snapshotRenderPositions()`, `renderSnapshotId()` |
| `widgets/eworldmapwidget.cpp`, `widgets/eenlistforcesdialog.cpp`, `widgets/eactionlistwidget.cpp`, `widgets/eminimap.cpp` | liczniki na krokach logiki |
| `esettings.h/.cpp`, `widgets/esettingsmenu.cpp`, `text/language.txt` | ustawienia |

**Bez zmian**: `engine/egameboardread.cpp` / `egameboardwrite.cpp`, `fileIO/`, format zapisu, logika akcji (poza opcjonalną fazą 5b).

## 6. Ryzyka

| Ryzyko | Wpływ | Mitygacja |
|---|---|---|
| Render dużej mapy na SDL_Renderer nie wyrabia 60 FPS | płynność gorsza niż oczekiwana | pomiar w fazie 0; `fps_limit`; render i tak nie spowalnia symulacji (akumulator, `sMaxSteps`) |
| Przeoczony licznik „per klatka” | coś animuje się 3× szybciej | audyt grepem (faza 2, pkt 4) + test porównawczy z trybem klasycznym |
| Ścinanie zakrętów / zła kolejność rysowania przy wysokich prędkościach | wizualne glitche | faza 5a (wyłączenie interpolacji postaci powyżej prędkości 25) |
| Teleporty interpolowane jako „przelot” | postać przelatuje przez mapę | próg `teleportDist` + snap |
| vsync różnie działa na Linux/X11, Windows, macOS | tearing albo stały limit | przełącznik vsync + `fps_limit` |
| Konflikty z upstreamem w `egamewidgetpaint.cpp` | trudny merge | minimalny diff w pliku rysowania; logika w nowych metodach i plikach; osobne commity per faza |
| Większe zużycie CPU/GPU (baterie w laptopach) | grzanie | `fps_limit`, tryb klasyczny |

## 7. Testy (manualne; projekt nie ma testów automatycznych)

Budowa i uruchomienie wg `CLAUDE.md` („Build and test step”). Każdy scenariusz sprawdzić w trybie płynnym (vsync, 60 Hz i jeśli możliwe 120 Hz) **i** w klasycznym.

**Tempo (regresja symulacji)**

- [ ] Przy każdej z 6 prędkości: liczba dni gry na minutę realną jest taka sama w obu trybach (stoper + data w UI, ±2%).
- [ ] Overlay: kroki logiki/s = 20 (przy max prędkości tyle, ile dziś wychodzi przy 5 iteracjach).
- [ ] Animacje budynków, wody, hipodromu i spawnerów mają to samo tempo co w trybie klasycznym (nagranie obok siebie).
- [ ] Tipy w grze i w dialogu werbunku znikają po tym samym czasie.

**Ruch**

- [ ] Walkerzy na drogach, zakręty, skrzyżowania, wejścia do budynków.
- [ ] Wozy z wołami/przyczepami (`cartTransporter`, `ox`, `trailer`): elementy nie rozjeżdżają się względem siebie.
- [ ] Żołnierze w formacji, walka, śmierć, zwłoki.
- [ ] Statki (`trireme`, `tradeBoat`, `enemyBoat`), potwory morskie (`scylla`, `kraken`).
- [ ] Pociski: łucznicy, oszczepnicy, ataki bogów i potworów.
- [ ] Teren z wysokościami (wzgórza), przejście przez hipodrom (`crosswalk`).
- [ ] Teleport/powrót (`eActionWithComeback`): brak „przelotu”.
- [ ] Spawn i znikanie postaci: brak mignięcia w (0,0).
- [ ] Wszystkie 4 kierunki obrotu mapy.
- [ ] Pauza i otwarte dialogi/info: nic nie „pływa”, postacie stoją.
- [ ] Prędkości 50/100 i max: brak teleportów, akceptowalny wygląd (faza 5a).

**Kamera**

- [ ] Krawędź ekranu w fullscreen i w oknie; brak przewijania po wyjściu kursora z okna.
- [ ] Strzałki: natychmiastowa reakcja bez opóźnienia autorepeatu, stała prędkość, brak reakcji przy wpisywaniu tekstu (np. nazwa zapisu).
- [ ] Środkowy przycisk: 1:1 z kursorem.
- [ ] Minimapa: klik i przeciąganie natychmiastowe.
- [ ] Zakładki i „pokaż zdarzenie”: animowany przejazd, przerwanie ręcznym scrollem.
- [ ] Trzęsienie ziemi: wstrząs widoczny, kamera wraca na miejsce.
- [ ] Zmiana rozmiaru kafla w trakcie przewijania.
- [ ] Edytor mapy (`mTem->visible()`, clamp wyłączony).
- [ ] Brak szczelin między kaflami i brak „pływania” postaci względem terenu przy wolnym przewijaniu.

**System**

- [ ] Minimalizacja/przywrócenie, alt-tab: brak nadrabiania ticków.
- [ ] Stare `settings.txt` bez nowych kluczy: włączone wartości domyślne.
- [ ] Zapis/odczyt gry: zgodność w obie strony ze starszą wersją (format niezmieniony).
- [ ] Mapa świata: tempo animacji jak przed zmianą.

## 8. Kryteria akceptacji

1. Przy domyślnej prędkości gry i vsync 60 Hz postacie i przewijanie są wizualnie płynne (brak 20-hercowego „ząbkowania”) na referencyjnym Macu z Apple Silicon przy widoku dużego miasta w `s30`.
2. Tempo symulacji i wszystkich animacji sprite'ów jest identyczne jak w trybie klasycznym (sekcja 7, „Tempo”).
3. Format zapisu niezmieniony; stare zapisy się wczytują.
4. Tryb klasyczny (`smooth_motion "false"`) zachowuje się jak obecna wersja.
5. Oba systemy budowania (CMake i qmake) kompilują projekt.

Wyniki pomiarów z fazy 0 (do uzupełnienia):

| Scenariusz | Render ms (przed) | Render ms (po) | FPS (po) |
|---|---|---|---|
| duże miasto, `s30` | | | |
| duże miasto, `s60` | | | |
| bitwa, dużo pocisków | | | |

## 9. Kolejność commitów (propozycja)

1. `Add frame clock and decouple render rate from logic rate` (fazy 0–2; interpolacja wyłączona, `alpha = 1`, edge scroll i strzałki w starym tempie). Wizualnie prawie bez zmian (płynniejsze jest tylko przeciąganie środkowym przyciskiem), ale to fundament pod kolejne fazy i punkt kontrolny „tempo gry się nie zmieniło”.
2. `Interpolate character and missile positions` (faza 3 + 5a).
3. `Smooth camera: velocity-based edge/keyboard scrolling, animated jumps, earthquake offset` (faza 4).
4. `Add smooth motion / vsync / fps limit settings` (faza 6).
5. (opcjonalnie) `Render trail for high game speeds` (faza 5b).

## 10. Stan implementacji

Zrobione:

- `eframeclock.h/.cpp`: stały krok logiki 50 ms, maks. 3 kroki na klatkę, `alpha`, reset po minimalizacji. Dodane do `CMakeLists.txt` i `eZeus.pro`.
- `emainwindow.cpp`: vsync (`SDL_RENDERER_PRESENTVSYNC` + `SDL_RenderSetVSync` po zmianie ustawień), pętla bez sztywnych 20 FPS (tryb klasyczny nadal śpi do 50 ms), limit FPS z ustawień (bez vsync domyślnie 240), overlay `EZEUS_SHOW_FPS=1` (fps, kroki logiki/s, średni czas klatki).
- `eGameWidget::logicStep()`: trzęsienie ziemi (offset tylko do renderu), `mFrame`/`mRotateFrame`, tipy, `board.incFrame()`, snapshot pozycji, pętla symulacji. W trybie klasycznym także stary edge scroll (35 px na krok).
- Interpolacja: `eCharacter::renderAbsPos()`, `eMissile::renderPos()`, `eGameBoard::snapshotRenderPositions()`. Postacie interpolowane dla prędkości gry 2/10/25 (faza 5a), pociski zawsze. Wykrywanie teleportów przez maksymalny możliwy dystans na krok.
- Kamera: `updateCamera()` (edge scroll tylko z fokusem myszy, strzałki trzymane przez `SDL_GetKeyboardState`, rampa prędkości), `panTo()` 250 ms ease-out dla „pokaż” z komunikatów, paneli danych, informacji i zakładek F1–F4. Minimapa, obrót mapy i zmiana rozmiaru kafla są natychmiastowe.
- Liczniki per klatka przeniesione na kroki logiki: `eworldmapwidget`, `eenlistforcesdialog`, `eactionlistwidget`, `eminimap`, `elineedit` (miganie kursora).
- Ustawienia: `smooth_motion`, `vsync`, `fps_limit` w `settings.txt`. Checkboxy „Smooth motion” i „VSync” w menu ustawień. `fps_limit` tylko w pliku. Nowe teksty w `text/language.txt` (z angielskim fallbackiem, gdy zainstalowany plik ich nie ma).

Odstępstwa od planu:

- Kamera trzyma `int mDX/mDY` plus ułamkową resztę (`mCamFracX/Y`) zamiast osobnego `double mCamX/Y`. Mniejszy diff, wszystkie istniejące `setDX/setDY` działają bez zmian.
- Snapshot pozycji jest robiony w każdym kroku logiki, także w pauzie (wtedy `prev == cur`).

Dodatkowo (poza zakresem planu, po testach na monitorze 21:9):

- Pełny ekran używa `SDL_WINDOW_FULLSCREEN_DESKTOP` i **dynamicznej szerokości**: `eMainWindow::resolution()` zwraca rozdzielczość efektywną. W oknie to rozdzielczość z ustawień, a w pełnym ekranie wysokość z ustawień (skala UI) i szerokość dopasowana do proporcji monitora (min. 4:3). Dzięki temu obraz zawsze wypełnia cały ekran. W `settings.txt` zapisywana jest nadal rozdzielczość wybrana przez gracza. Przełączenie pełnego ekranu w menu ustawień przebudowuje menu z niezatwierdzonymi zmianami.
