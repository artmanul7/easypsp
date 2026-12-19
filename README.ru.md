<p align="center"><img src="media/easypsp-logo.png" width="180" alt="Логотип EasyPSP"></p>

<h1 align="center">EasyPSP 0.0.5</h1>

[English](README.md) · **Русский** · [简体中文](README.zh-CN.md)

**Игры PSP на Anbernic RG DS и RG DS Plus с BananaOS.** EasyPSP основан на [PPSSPP 2.0](https://github.com/hrydgard/ppsspp). Играйте на любом экране, а на втором откройте сенсорную панель управления, карту или статистику боя. Для совместимых изданий можно скачать патчи **4:3** прямо в эмуляторе и заполнить весь экран.

[Релиз](https://github.com/artmanul7/easypsp/releases/tag/v0.0.5) · [Установщик](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/Install-EasyPSP.sh) · [Замеры производительности](https://github.com/artmanul7/easypsp/blob/v0.0.5/bananaos/PERFORMANCE-0.0.5.md) · [Исходный код](https://github.com/artmanul7/easypsp/tree/v0.0.5) · [Сообщить о проблеме](https://github.com/artmanul7/easypsp/issues)

## Установка и обновление

Для обеих моделей подходит один пакет. Входящему в него модулю графического драйвера Mali нужна 64-битная BananaOS для ARM с ядром `7.2.7-banana`.

- **Из магазина** — подключитесь к Wi-Fi, найдите EasyPSP в BananaOS Store, установите и откройте **Apps → EasyPSP**.
- **Вручную** — если эмулятора нет в магазине, скопируйте [Install-EasyPSP.sh](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/Install-EasyPSP.sh) в `BANANA/store/tiles`. Включите Wi-Fi и запустите **Apps → Install-EasyPSP**. После установки откройте **Apps → EasyPSP**.
- **Игры** — скопируйте свои образы `.iso`, `.cso` или `.chd` в `BANANA/roms/psp`. На приставке откройте в эмуляторе папку `/data/roms/psp`.
- **Обновление** — сначала сохранитесь в самой игре. Откройте **Settings → System → EasyPSP → Check for updates**, выберите **Install the new version**, затем **Restart EasyPSP**. Стабильные версии используют общие настройки, раскладку и сохранения. Быстрые сохранения могут быть несовместимы между версиями.

## Два экрана в игре

<p align="center">
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/jeanne-darc.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/jeanne-darc.png" width="32%" alt="Jeanne d’Arc в 4:3 и характеристики участников боя"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/gta-lcs.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/gta-lcs.png" width="28%" alt="GTA Liberty City Stories и карта на нижнем экране"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/ghost-of-sparta.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/ghost-of-sparta.png" width="36%" alt="God of War и тёмный Dashboard"></a>
</p>

В **Jeanne d’Arc** и **GTA: Liberty City Stories** игра занимает весь верхний экран в формате 4:3. Снизу видны характеристики участников боя или карта. На фото GTA показана ранняя версия. В 0.0.5 жёлтый след убрали. В **God of War: Ghost of Sparta** сохранён широкий формат PSP, а снизу открыт Dashboard.

<p align="center">
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/dashboard-light.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/dashboard-light.png" width="48%" alt="Светлый Dashboard для The Sims 2"></a>
  <a href="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/lumines.png"><img src="https://raw.githubusercontent.com/artmanul7/easypsp/3c9d36cf82158bba62b9ce138aaebdd99c0fc7ae/bananaos/gallery/lumines.png" width="48%" alt="Следующие блоки и счёт в Lumines"></a>
</p>

Светлый **Dashboard** с обложкой The Sims 2 и компаньон **Lumines** с тремя следующими блоками. Оба примера отрисованы на ПК кодом второго экрана 0.0.5 с тестовыми данными. Нажмите на изображение, чтобы открыть его в полном размере.

## Как настроить второй экран

Откройте **Settings → Duo and Aspect Ratio**.

- В **Screen** выберите игровой экран. Сохраните игру перед перезапуском. Яркость верхнего и нижнего экранов регулируется отдельно в **Top screen brightness** и **Bottom screen brightness**. Значение **System** возвращает яркость BananaOS.
- **Second screen view** задаёт режим для всех игр. На панели **Dashboard** можно поставить игру на паузу, включить ускорение, сохранить или загрузить состояние. **Game companion** показывает данные совместимой игры. В меню паузы можно сменить режим до конца текущего сеанса.
- В **How Duo Works** перечислены все 11 игр, их коды и ревизии. Для остальных изданий открывается Dashboard. На RG DS Plus верхний экран не реагирует на касания, поэтому для сенсорного управления оставьте Dashboard снизу.
- Снимите галочку **Use second screen**, чтобы играть на одном экране. Клавиатура для полей ввода EasyPSP тогда откроется на игровом экране.

## Как играть в 4:3

1. Откройте папку с играми. Перейдите в **Settings → Duo and Aspect Ratio → Find aspect ratio patches**. Запустите поиск и скачайте подходящие патчи. **AR ↓** означает, что патч можно скачать, **AR ✓** — он уже доступен без интернета.
2. Выберите общий формат в **Global Aspect Ratio** или отдельный для игры в **Game info → Aspect ratio**. Вернуть широкий экран можно через **Original PSP (16:9)**.
3. Для патчей нужны читы. Вместе с ними могут сработать другие включённые коды, в том числе меняющие камеру. Режим Hardcore в RetroAchievements блокирует читы. **Remove all aspect ratio patches** удаляет скачанные моды и сохраняет игровой прогресс.

Внизу раздела Duo есть две инструкции — **How Duo Works** и **How Aspect Ratios Work**.

## Управление

| Кнопки по умолчанию | Действие |
|---|---|
| Menu (F) | Открыть меню паузы |
| Select + Menu | Выйти в BananaOS |
| Select + вверх / вниз на крестовине | Изменить яркость игрового экрана |
| R2 | Ускорение |
| L2 | Перемотка назад, если включена запись |

В сочетаниях сначала зажмите Select. Переназначить кнопки можно в **Settings → Controls → Control mapping**. В разделе Duo для **Fast Fwd** выберите переключение по нажатию (**Toggle**) или ускорение при удержании (**Hold**). Для экономии памяти запись истории по умолчанию выключена. Включить её можно в **Settings → General → Rewind Snapshot Interval**.

## Производительность на RG DS Plus

**Smart Auto Frameskip** включён по умолчанию в новом профиле. Если скорость устойчиво падает ниже 90%, эмулятор начинает пропускать отдельные кадры. Два подряд он не пропускает. Когда скорость восстановится, пропуски прекратятся. Это помогает сохранить темп игры и уменьшить перебои звука, хотя движение может выглядеть менее плавным. Если заметите мерцание, попробуйте отключить Smart в **Settings → Graphics → Speed Hacks**. Штатный режим Auto тоже доступен.

| Сцена | 0.0.4 | 0.0.5 · прежние настройки | 0.0.5 · новые настройки + Smart |
|---|---:|---:|---:|
| GTA LCS · поездка с картой | 23,7% / 7,23 | 100,0% / 30,04 | 100,0% / 30,04 |
| GTA LCS · на месте с картой | 100,0% / 29,95 | 100,0% / 29,95 | 100,0% / 29,95 |
| WipEout Pure · компаньон | 62,8% / 37,54 | 76,8% / 46,0 | 100,0% / 34,25 |
| God of War: Ghost of Sparta · Dashboard | 86,0% / 51,36 | 87,6% / 52,18 | 99,4% / 44,45 |

В ячейках указаны **скорость эмуляции / кадры в секунду на экране**. Короткие замеры проведены на BananaOS 0.8.1 с Vulkan 1× и двумя включёнными экранами. У каждого варианта был свой прогретый кэш шейдеров. В GTA во время поездки пик потребления ОЗУ процессом снизился с 476 до 333 МиБ. В [подробном отчёте](https://github.com/artmanul7/easypsp/blob/v0.0.5/bananaos/PERFORMANCE-0.0.5.md) есть сравнение с выключенным экраном, расход памяти и результаты экспериментов. [Скачать CSV](https://raw.githubusercontent.com/artmanul7/easypsp/v0.0.5/bananaos/benchmarks-0.0.5.csv).

У RG DS Plus 1 ГБ ОЗУ и два экрана 1024×768. У RG DS 3 ГБ и два экрана 640×480. В таблице приведены результаты только для Plus. Для тяжёлых игр начните с 1× и попробуйте Dashboard или один экран. Экспериментальные разрешения 0,75× и 0,5× могут ухудшить изображение.

## Помощь и разработка

В [сообщении об ошибке](https://github.com/artmanul7/easypsp/issues) укажите приставку, версию BananaOS, код и ревизию игры из **Game info**, режим второго экрана и шаги для повторения проблемы. Пригодится фото ошибки. Журналы находятся в `/data/banana/easypsp/userdata/logs`.

Перед удалением EasyPSP скопируйте `/data/banana/easypsp/userdata` в безопасное место. Удаление папки `/data/banana/easypsp` сотрёт и сохранения. Ярлык находится в `/data/store/tiles/EasyPSP.sh`.

Для портирования и доработок используйте [код 0.0.5](https://github.com/artmanul7/easypsp/tree/v0.0.5) и [архив исходников](https://github.com/artmanul7/easypsp/releases/download/v0.0.5/easypsp-0.0.5-gpl-sources.tar.gz). В основной ветке репозитория остался более ранний код. К нему относятся [технические заметки](docs/TECHNICAL.md) и [инструкция по сборке](docs/BUILDING.md). На время работы EasyPSP загружает комплектный драйвер Mali Vulkan, а при выходе возвращает Panfrost.

## На какие ещё приставки можно попробовать перенести EasyPSP

Эти 28 моделей взяты из [списка EasyCast](https://github.com/artmanul7/easycast/blob/5b5982c1a944b2e35f7f189901ffd47ee6c14c28/README.md#porting-easycast). **На них EasyPSP не тестировали.** Это ориентир для разработчиков, которые хотят адаптировать эмулятор. Готовый пакет предназначен только для RG DS и RG DS Plus. Перед портированием проверьте чип конкретной ревизии, модуль ядра, драйвер Vulkan, вывод изображения, управление и доступную память. На одноэкранных моделях нужно предусмотреть работу с выключенным Duo.

**RK3566**

- **Anbernic** — RG353M, RG353P, RG353PS, RG353V, RG353VS, RG503, RG ARC-D, RG ARC-S
- **Powkiddy** — RGB10 Max 3, RGB20 Pro, RGB20SX, RGB30, RK2023, X35H, X35S, X55
- **MINILOONG** — Pocket 1
- **Miyoo** — Flip
- **Game Kiddy** — GKD Mini Plus, GKD Mini Plus Classic
- **GameMT** — E5 Plus, E6 Plus
- **Game Console** — R40S, R46S

**RK3562**

- **AISLPC** — RG52 MINI, Pocket AIS, RG43H PRO, RG43V PRO

## Благодарности и лицензии

- [PPSSPP](https://github.com/hrydgard/ppsspp) разработали Хенрик Рюдгорд и другие участники проекта. См. [оригинальный README](README-ppsspp.md). EasyPSP распространяется под [GPL-2.0 или более поздней версии](LICENSE.TXT). Для пользовательского драйвера Mali из [ROCKNIX/libmali](https://github.com/ROCKNIX/libmali) действует отдельное лицензионное соглашение из комплекта поставки.
- Дизайн компаньонов и чтение игровых данных основаны на [PPSSPP Duo](https://github.com/mkaflowski/PPSSPP-Duo). Патчи формата экрана предоставляет [PPSSPP Aspect Ratio Mods](https://github.com/MarsInsanity/PPSSPP-Aspect-Ratio-Mods). Идею умного пропуска кадров подсказал проект [Peel-3DS](https://github.com/xjchan/Peel-3DS).
- [BananaOS](https://github.com/Bananalinux/BananaLinux) · [EasyCast для Dreamcast](https://github.com/artmanul7/easycast)

Спасибо сообществу BananaOS за тестирование и отзывы. EasyPSP — независимый любительский проект, созданный с помощью ИИ. Проект не связан с Sony.
