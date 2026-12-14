# Игровые движки

| ЛР | Проект | Среда | Материалы |
|---|---|---|---|
| 1 | [Архив символов](01_ArchiveMemo/) | Godot 4.5.1 | [Дизайн](Design/LR_01_Design.docx) · [Видео](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/2d31f48313836133bc8280869d7de4aa49cae625/Videos/01_ArchiveMemo.mp4) |
| 2 | [Сигнальный лабиринт](02_SignalMaze/) | Unreal Engine 5.8 | [Дизайн](Design/LR_02_Design.docx) · [Видео](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/2d31f48313836133bc8280869d7de4aa49cae625/Videos/02_SignalMaze.mp4) |
| 3 | [Сигналы теплицы](03_Greenhouse/) | Three.js | [Дизайн](Design/LR_03_Design.docx) · [Видео](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/2d31f48313836133bc8280869d7de4aa49cae625/Videos/03_Greenhouse.mp4) |
| 4 | [Архив символов. Дуэль](04_ArchiveMemoDuel/) | Godot 4.5.1 | [Дизайн](Design/LR_04_Design.docx) · [Видео](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/2d31f48313836133bc8280869d7de4aa49cae625/Videos/04_ArchiveMemoDuel.mp4) |
| 5 | [Сигналы теплицы AR](05_GreenhouseAR/) | Three.js и js-aruco2 | [Дизайн](Design/LR_05_Design.docx) · [Видео](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/2d31f48313836133bc8280869d7de4aa49cae625/Videos/05_GreenhouseAR.mp4) |

## Запуск

- **ЛР 1 и 4.** Импортировать `project.godot` в Godot, дождаться импорта текстур и нажать F5. В одиночной игре карты открываются мышью или через Tab и Enter. В дуэли используются WASD и F, стрелки и Enter. R сбрасывает партию.
- **ЛР 2.** Разместить проект в каталоге с латинским путём. Для сборки под Windows требуются Unreal Engine 5.8, инструменты C++ и Windows SDK. Запустить `Build-and-Open.bat`, в редакторе нажать Play, в игровом окне — Enter. Движение по сетке выполняется клавишами WASD или стрелками.
- **ЛР 3 и 5.** Из каталога игры выполнить `python serve.py` или запустить `Start.bat`. Нужны Python 3 и браузер с WebGL 2. Обычная версия открывается на `localhost:8033`, AR — на `localhost:8035`. В экранном режиме доступны мышь и цифры 1–9. Для AR нужен [маркер №23](05_GreenhouseAR/marker.svg) с белым полем и доступ к камере. Подтверждение — пробел или «Поймать».

## Контекст и границы

Каждый проект запускается отдельно. У первой и четвёртой работ одинаковые правила сравнения карт, у третьей и пятой — одинаковая модель начисления очков. Исходники этих модулей лежат в каждой поставке. Обновление одной копии не меняет другую.

| Пользователь | Где выполняется партия | Вход и результат |
|---|---|---|
| Один игрок или два за одной клавиатурой | Процесс Godot, одна сцена `Main` | Выбор карт, открытые пары, очки и время |
| Один игрок | Игровой мир Unreal, режим `ASignalMazeMode` | Направление движения, состояние сектора и выхода |
| Один игрок в браузере | Вкладка с JavaScript и WebGL | Выбор ячейки, серия и счёт. В AR также используется видеопоток камеры |

Состояние партии хранится в памяти до перезапуска. У браузерных игр Python обслуживает только запросы файлов через петлевой интерфейс. Видеокадры обрабатываются во вкладке.

## ЛР 1. Владение картами и данными партии

[Сцена Main](01_ArchiveMemo/Main.tscn) содержит один корневой `Control`. [Скрипт сцены](01_ArchiveMemo/main.gd#L33) создаёт сетку и кнопки. [Rules](01_ArchiveMemo/rules.gd) хранит колоду, ход и результат. В диаграмме закрашенный ромб обозначает владение, пунктир — использование ресурса.

```mermaid
classDiagram
    Control <|-- Main
    RefCounted <|-- Rules
    Main "1" *-- "0..1" Rules : game
    Main "1" *-- "1" GridContainer : grid
    GridContainer "1" *-- "12..20" Button : cards
    Main ..> Texture2D : FACES
    class Main {
        float remaining
        float waiting
        load_board()
        pick(index)
        refresh_cards()
    }
    class Rules {
        Array deck
        Array opened
        Dictionary solved
        load_stage()
        choose(index) Result
        close_miss()
    }
    class Button {
        Texture2D icon
        bool disabled
    }
```

**Наблюдатель.** Каждая кнопка передаёт свой индекс через `pressed.connect(pick.bind(index))`. Кнопка хранит только отображение карты. Метод `choose` сравнивает значения в `deck`, а `refresh_cards` выбирает PNG по номеру пары. Поэтому замену рисунка можно выполнить без изменения правил.

**Ограничение.** В колоде каждого уровня ровно по две карты одного вида. Во время несовпадения `opened` содержит две позиции. Контроллер на 0,85 секунды блокирует ввод, а модель дополнительно отвергает третий выбор. Таймер партии продолжает идти.

## ЛР 2. От сетки до игрового мира

[Конфигурация](02_SignalMaze/Config/DefaultEngine.ini) выбирает карту Entry и режим `ASignalMazeMode`. Модуль `SignalMaze` связывает структуру [GridMaze](02_SignalMaze/Source/SignalMaze/GridMaze.h) с [компонентами мира и HUD](02_SignalMaze/Source/SignalMaze/SignalMazeMode.cpp). Стрелки показывают, какие данные переходят от генератора к сцене и что меняет каждый ход.

```mermaid
flowchart TB
    subgraph Grid["GridMaze · C++"]
        seed["Номер сектора"] --> dfs["Обход в глубину со стеком"]
        dfs --> cuts["Дополнительные проходы"]
        cuts --> cells["Open · проходимость"]
        cells --> bfs["Обход в ширину"]
        bfs --> goals["Маяки и выход"]
        cells --> step["Step · проверка клетки"]
        goals --> step
    end
    subgraph World["Игровой мир Unreal"]
        setup["SetSector"] --> tiles["Пол и стены"]
        tick["Tick · клавиши и время"] -->|направление| step
        tokens["UpdateTokens"] --> objects["Робот, маяки, рамка выхода"]
        hud["DrawHUD · проекция и счёт"]
    end
    cells -->|статическая сетка| setup
    step -->|новая позиция и оставшиеся маяки| tokens
    step -->|состояние сектора| hud
    goals -->|первичная расстановка| tokens
```

**Разделение модели и представления.** `Open[y * Width + x]` задаёт доступность клетки. Меши стен не участвуют в проверке столкновений. `CellCenter` переводит клетку в координаты мира и для экземпляров меша, и для экранных меток. `SetSector` строит стены один раз на сектор, `UpdateTokens` обновляет динамические элементы при успешном шаге.

**Конечный автомат.** `ERun` принимает значения `Ready`, `Running`, `Escaped` и `Timeout`. Только в `Running` обрабатывается движение. Условие `Complete` требует одновременно пустого списка маяков и позиции робота на выходе. После первого и второго секторов действует задержка 0,7 с, после третьего — переход в `Escaped`. На все секторы выделено 180 секунд.

## ЛР 3. Загрузка сцены и обработка попадания

Верхняя часть диаграммы показывает загрузку двух моделей, нижняя — обработку повторяющихся действий. Возврат номера ячейки отделяет расчёт попадания в пространстве от начисления очков.

```mermaid
sequenceDiagram
    actor P as Игрок
    participant UI as main.js
    participant V as GreenhouseView
    participant S as serve.py
    participant G as GreenhouseGame
    UI->>V: create(arena)
    par Загрузка ростка
        V->>S: GET crops_leafsStageA.glb
        S-->>V: GLB
    and Загрузка кактуса
        V->>S: GET cactus_short.glb
        S-->>V: GLB
    end
    V-->>UI: Сцена готова
    P->>UI: Начать
    UI->>G: start()
    loop Кадр браузера
        UI->>G: update(delta)
        UI->>V: show(active, elapsed), draw()
    opt Действие игрока между кадрами
    alt Указатель
        P->>UI: Координаты
        UI->>V: pick(x, y)
        V-->>UI: Индекс или -1
    else Клавиша
        P->>UI: Цифра 1–9
        UI->>UI: Перевод в индекс 0–8
    end
    UI->>G: select(cell)
    G-->>UI: hit, decoy, miss или null вне партии
    UI-->>P: Счёт и серия в следующем кадре
    end
    end
```

[GreenhouseGame](03_Greenhouse/model.js) владеет временем, целью и серией. [GreenhouseView](03_Greenhouse/view.js) владеет сценой, камерой и лучом выбора. [main.js](03_Greenhouse/main.js) связывает модель с DOM и циклом кадров. При ошибке загрузки `create` возвращает отклонённый Promise, запуск блокируется и появляется сообщение об ошибке.

**Внедрение зависимости.** Конструктор `GreenhouseGame` принимает генератор случайных чисел. При постоянном значении 0,5 первые четыре индекса равны 4, 5, 4, 5. При попадании в каждую цель счёт изменяется от 10 до 22, затем до 36 и 31. Такой сценарий воспроизводится без WebGL.

## ЛР 4. Право хода в дуэли

[Контроллер ввода](04_ArchiveMemoDuel/main.gd#L221) хранит две позиции курсоров, а [общий объект правил](04_ArchiveMemoDuel/rules.gd) — один `active`, список открытых карт и счёт обоих игроков. Состояния одного хода ниже выводятся из `opened`, `waiting` и `transition`.

```mermaid
stateDiagram-v2
    [*] --> First
    state "Выбор первой карты" as First
    state "Выбор второй карты" as Second
    state "Две разные карты видимы" as Miss
    state "Пара записана владельцу" as Match
    state "Смена поля" as Stage
    state "Сравнение очков" as Result
    First --> Second : подтверждение активного игрока
    Second --> Second : повтор той же карты
    Second --> Miss : разные рисунки
    Miss --> First : 0,85 с / смена игрока
    Second --> Match : одинаковые рисунки
    Match --> First : остались карты / тот же игрок
    Match --> Stage : закрыты все пары поля 1 или 2
    Stage --> First : 1 с / тот же игрок
    Match --> Result : последняя пара третьего поля
    Result --> [*]
```

**Конечный автомат хода.** Движение любого курсора меняет только его позицию. Подтверждение проходит при `player == game.active`. Совпадение сохраняет владельца обеих карт в `solved`, а `close_miss` меняет игрока только после задержки. При переходе между полями позиции курсоров сбрасываются, счёт и ход сохраняются.

**Общее условие завершения.** Из любого состояния партии при истечении 210 секунд вызывается `finish(false)`. В обоих вариантах завершения результат определяется сравнением двух счетов, включая ничью.

## ЛР 5. Поток данных от камеры до грядки

Стрелки показывают данные. Видеопоток одновременно служит фоном и источником кадров для распознавания. У распознавания и рендеринга разная частота.

```mermaid
flowchart TB
    feed["Камера → HTML video"] -->|фон| screen["Экран"]
    feed -->|кадр на Canvas 2D| ar["AR.Detector"]
    ar -->|углы ID 23| pose["POS.Posit"]
    ar -->|метка потеряна| pause["Пауза"]
    pose -->|поза некорректна| pause
    pose -->|поворот и перенос| rig["Группа rig"]
    rig -->|прозрачный слой WebGL| screen
    rig -->|геометрия ячеек| ray["Луч из центра"]
    ray -->|индекс| model["GreenhouseGame"]
    model -->|активная цель| rig
    pause -.->|закрывает ввод и шаг времени| model
```

**Адаптер.** [MarkerTracking](05_GreenhouseAR/tracking.js) изолирует доступ к камере, преобразование углов и проверку позы. До следующей проверки через 55 мс он возвращает прошлую оценку. [Контроллер](05_GreenhouseAR/main.js#L45) получает позу или `null`. Во втором случае он скрывает поле, блокирует выбор и пропускает обновление модели. Возврат метки продолжает ту же партию.

**Компоновщик.** В [GreenhouseView](05_GreenhouseAR/view.js#L114) объекты поддона, клеток и растений входят в одну группу `rig`. Поворот и перенос группы меняют положение всех дочерних объектов. Для подтверждения используется `pick(0, 0)`. При переходе в экранный режим видеодорожки останавливаются, партия сбрасывается.

## Ресурсы и зависимости

Рисунки карт — [Animal Pack](https://kenney.nl/assets/animal-pack), модели — [Nature Kit](https://kenney.nl/assets/nature-kit) от Kenney, CC0. Файлы лицензий лежат в `cards` и `models`. Модули [Three.js](03_Greenhouse/vendor/LICENSE-three.txt) и [js-aruco2](05_GreenhouseAR/vendor/LICENSE-js-aruco2.txt) поставляются в `vendor`.
