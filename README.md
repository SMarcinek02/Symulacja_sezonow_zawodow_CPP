# ski_jump_sim

Projekt akademicki w C++23 symulujący indywidualny Puchar Świata mężczyzn w skokach narciarskich 2026/2027. Program rozgrywa jeden sezon albo szacuje metodą Monte Carlo szanse każdego zawodnika na zwycięstwo w klasyfikacji generalnej, podium i TOP 10.

## Model i punktacja

1. **Skok.** Dla punktu konstrukcyjnego K i standardowej zmiennej normalnej Z model losuje odległość jako K × (skill + 0,04 × Z). Odległość ogranicza do przedziału 60–125% K i zapisuje z krokiem 0,5 m. Każda z pięciu ocen ma postać style + 0,75 × Z + 0,35 × E, gdzie E to niezależna zmienna normalna dla danego sędziego. Oceny są ograniczone do 0–20 pkt i zaokrąglane do 0,5 pkt.
2. **Konkurs.** Każdy zawodnik oddaje pierwszy skok. Do finału awansuje najlepsza trzydziestka oraz wszyscy remisujący na granicy awansu. Nota za skok łączy punkty za odległość względem K i sumę trzech środkowych ocen sędziowskich. Finalistów klasyfikuje się według sumy obu not, a pozostali zajmują dalsze miejsca według noty pierwszej serii. Punkty Pucharu Świata przyznaje się za **miejsce w konkursie** według tabeli FIS od 100 pkt za pierwsze miejsce do 1 pkt za trzydzieste. Przy wspólnym miejscu każdy otrzymuje pełną punktację za tę pozycję. [Regulamin PŚ FIS 2026/2027](docs/fis_world_cup_rules_2026_27.pdf)
3. **Sezon.** Program sumuje punkty PŚ ze wszystkich konkursów. Przy równej sumie porównuje liczbę pierwszych, drugich, trzecich i kolejnych miejsc. Pełna równość daje wspólne miejsce. Model używa stałej obsady i standardowych dwóch serii w całym kalendarzu. Wiatr i kompensacja za belkę mają zerowy wpływ na notę.
4. **Monte Carlo.** Każdy sezon zaczyna od zerowej klasyfikacji. Prawdopodobieństwo to liczba sezonów zakończonych odpowiednio na miejscu 1, 1–3 lub 1–10 podzielona przez liczbę symulacji. Wspólne miejsce liczy się dla każdego remisującego zawodnika. Średnia punktów PŚ to suma punktów ze wszystkich prób podzielona przez ich liczbę.

Program inicjalizuje generator **std::mt19937** raz na uruchomienie. Ziarno określa początek strumienia liczb losowych, a kolejne konkursy i sezony korzystają z jego dalszych wartości. To samo ziarno, dane i środowisko kompilacji pozwalają odtworzyć wynik.

**Parametry skill i style są demonstracyjne. Wyniki opisują zachowanie tego modelu i nie stanowią rzeczywistej prognozy sportowej.**

## Struktura projektu i dane

| Ścieżka | Zawartość |
|---|---|
| src/ | Struktury Athlete, Competition, JumpResult, CompetitionResult i SeasonResult oraz moduły punktacji, konkursu, sezonu, Monte Carlo i CSV. Program korzysta z std::vector, std::array, std::sort i 64-bitowych liczników Monte Carlo. |
| data/ | Obsada i kalendarz wejściowy. |
| docs/ | Regulamin FIS i [źródła dat oraz parametrów skoczni](docs/calendar_sources.md). |
| tests/ | Testy jednostkowe i testy wiersza poleceń uruchamiane przez CTest. |
| results/ | [Zapis końcowego eksperymentu](results/monte_carlo_1000000.csv). |
| build/ | Lokalna konfiguracja CMake, pliki wykonywalne, logi testów i robocze eksporty. |

Pliki wejściowe CSV mają nagłówek, separator przecinkowy i kropkę dziesiętną.

- **data/athletes.csv** — id, firstName, lastName, nation, skill, style. ID musi być unikalne, skill należy do przedziału 0,80–1,20, a style do przedziału 0–20.
- **data/competitions.csv** — id, date, venue, hillType, kPoint, hillSize. Data ma format RRRR-MM-DD. Typ skoczni to Normal, Large lub Flying. Kolumna hillSize jest opcjonalna. K i HS oznaczają osobne parametry skoczni, zapisane w metrach.
- **Eksport Monte Carlo** zawiera id, name, nation, winProbabilityPercent, podiumProbabilityPercent, top10ProbabilityPercent i averageWorldCupPoints. Terminal pokazuje 10 najwyżej sklasyfikowanych zawodników według szansy zwycięstwa, a CSV zawiera całą obsadę.

## Kompilacja, testy i uruchomienie

Potrzebne są Windows, PowerShell, MinGW-w64 z GCC obsługującym C++23, CMake 3.24 lub nowszy oraz Ninja. Zweryfikowana konfiguracja używa GCC 12.2.0. Polecenia cmake, ctest, g++ i ninja powinny być dostępne w PATH. Projekt korzysta z biblioteki standardowej C++.

Polecenia wykonaj w PowerShell z katalogu projektu zawierającego CMakeLists.txt.

~~~powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
~~~

~~~powershell
.\build\ski_jump_sim.exe --help
.\build\ski_jump_sim.exe --simulations 1 --seed 42
.\build\ski_jump_sim.exe --athletes .\data\athletes.csv --competitions .\data\competitions.csv --seed 42 --simulations 1000 --output .\build\monte_carlo_1000.csv
~~~

Domyślne ścieżki to data/athletes.csv i data/competitions.csv. Domyślne ziarno to 42, a domyślna liczba sezonów to 1. Jeden sezon pokazuje zwycięzców konkursów i pełną klasyfikację generalną. Argument --output zapisuje statystyki przy co najmniej dwóch symulacjach.

## Wynik końcowy

Przebieg **1 000 000 sezonów** z 27 konkursami i 40 zawodnikami zajął **1551,5230 s**, czyli około **25 min 52 s**. Poniżej pięć najwyższych oszacowań szansy zwycięstwa.

| Zawodnik | Zwycięstwo | Podium | TOP 10 | Średnie pkt PŚ |
|---|---:|---:|---:|---:|
| Erik Strand | 89,2670% | 99,9972% | 100,0000% | 2029,64 |
| Lukas Hofer | 10,6856% | 99,4786% | 100,0000% | 1777,47 |
| Luka Novak | 0,0347% | 52,6310% | 100,0000% | 1412,23 |
| Kamil Stoch | 0,0104% | 29,9415% | 100,0000% | 1352,81 |
| Ryoyu Kobayashi | 0,0023% | 16,2492% | 100,0000% | 1298,22 |

[Pełny wynik dla 40 zawodników](results/monte_carlo_1000000.csv)
