# Игровые движки

Пять игр на Godot, Unreal Engine и Three.js. В таблице собраны исходники, снимки работающих игр и документы Word. [Схемы игрового цикла](Design/) и [архитектуру](Documentation/) можно посмотреть прямо на GitHub.

| ЛР | Проект и код | Среда | Материалы |
|---|---|---|---|
| 1 | [Архив символов](01_ArchiveMemo/) | Godot 4.5.1 | [Видео · 0:39](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/refs/heads/main/Videos/01_ArchiveMemo.mp4) · [Кадр](Documentation/screens/01.png) · [Дизайн](Design/LR_01_Design.docx) · [Архитектура](Documentation/LR_01_Code.docx) |
| 2 | [Сигнальный лабиринт](02_SignalMaze/) | Unreal Engine 5.8 | [Видео · 0:48](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/refs/heads/main/Videos/02_SignalMaze.mp4) · [Кадр](Documentation/screens/02.png) · [Дизайн](Design/LR_02_Design.docx) · [Архитектура](Documentation/LR_02_Code.docx) |
| 3 | [Сигналы теплицы](03_Greenhouse/) | Three.js | [Видео · 0:49](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/refs/heads/main/Videos/03_Greenhouse.mp4) · [Кадр](Documentation/screens/03.png) · [Дизайн](Design/LR_03_Design.docx) · [Архитектура](Documentation/LR_03_Code.docx) |
| 4 | [Архив символов: дуэль](04_ArchiveMemoDuel/) | Godot 4.5.1 | [Видео · 1:03](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/refs/heads/main/Videos/04_ArchiveMemoDuel.mp4) · [Кадр](Documentation/screens/04.png) · [Дизайн](Design/LR_04_Design.docx) · [Архитектура](Documentation/LR_04_Code.docx) |
| 5 | [Сигналы теплицы AR](05_GreenhouseAR/) | Three.js и ArUco | [Видео · 0:28](https://github.com/Ponyaaaa0101/Game-Engines-Labs/raw/refs/heads/main/Videos/05_GreenhouseAR.mp4) · [Кадр](Documentation/screens/05.png) · [Дизайн](Design/LR_05_Design.docx) · [Архитектура](Documentation/LR_05_Code.docx) |

## Запуск

**ЛР 1 и 4.** В Godot 4.5.1 импортируйте проект через `project.godot`, дождитесь импорта PNG и нажмите F5. В Windows можно открыть `Play.bat`, если Godot лежит в `Tools\Godot` рядом с папками работ или доступен как `godot.exe` в PATH.

В одиночной игре выбирайте карты мышью или клавишами Tab и Enter. В дуэли И1 использует WASD и F, И2 использует стрелки и Enter. Для перезапуска нажмите R.

**ЛР 2.** Разместите проект в каталоге с латинским путём, например `C:\GameEngines\02_SignalMaze`. Нужны Unreal Engine 5.8 и инструменты сборки C++. Откройте `Build-and-Open.bat`, затем Play в редакторе и Enter в окне игры. Подробности о [генерации лабиринта и выборе C++](02_SignalMaze/).

**ЛР 3 и 5.** Из соответствующей папки запустите `Start.bat` или `python serve.py` с Python 3. Оставьте сервер открытым. Настольная версия работает на [localhost:8033](http://localhost:8033/), AR на [localhost:8035](http://localhost:8035/). Нужен браузер с WebGL 2. В экранном режиме нажимайте на участки или используйте цифры 1–9.

Для AR распечатайте [маркер №23](05_GreenhouseAR/marker.svg) с белым полем через `Marker.html`. Нажмите «Включить AR», разрешите камеру и покажите ей весь маркер. Нажмите «Начать», наведите центр кадра на росток и нажмите пробел. Если убрать маркер, игра встанет на паузу. [Порядок демонстрации в Word](05_GreenhouseAR/Пояснение%20к%205%20лабе%20.docx).

## Как выглядят игры

| Пара в дуэли | Сектор в Unreal |
|---|---|
| ![Открытая пара панд](Documentation/screens/04.png) | ![Маяки и выход](Documentation/screens/02.png) |
| **Росток** | **Колючка** |
| ![Модель ростка](Documentation/screens/03.png) | ![Модель кактуса](Documentation/screens/cactus.png) |

[Кадр с тестовым видеопотоком AR](Documentation/screens/05.png) · [Видеодемонстрации пяти игр](Videos/)

## Графика и библиотеки

- Карты используют десять PNG из [Animal Pack](https://kenney.nl/assets/animal-pack) от Kenney. В каждой игре файлы и лицензия CC0 находятся в `cards`.
- В обеих теплицах из [Nature Kit](https://kenney.nl/assets/nature-kit) от Kenney взяты модели [ростка](03_Greenhouse/models/crops_leafsStageA.glb) и [кактуса](03_Greenhouse/models/cactus_short.glb). Лицензия CC0 лежит в `models`. Материалы окрашиваются при загрузке.
- В `vendor` лежат локальные модули [Three.js](03_Greenhouse/vendor/LICENSE-three.txt), включая GLTFLoader и BufferGeometryUtils с относительными импортами. В пятой работе также используется [js-aruco2](05_GreenhouseAR/vendor/LICENSE-js-aruco2.txt).
