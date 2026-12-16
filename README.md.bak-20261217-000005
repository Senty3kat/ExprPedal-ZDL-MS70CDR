# ExprPedal 0.37 (English)

Expression pedal controller for Zoom MS-70CDR (firmware 2.10, DialUp CFW 5.91+). The pedal turns an external expression pedal into a remote control for **any knob of any effect** in the patch. While you move the pedal, the effect also draws an animated pedal picture on the LCD.

Version 0.29: the ZDL file is at the repository root, sources are in `effects/`. Effect ID 517, category Dynamics (gid 1). Works with the merged `dialup-expr` hook from DialUp CFW 5.91; the ZDL itself never calls firmware.

![ExprPedal on the MS-70CDR screen](docs/screen.png)

## Install

1. Copy `ExprPedal.ZDL` and `ExprPedal.png` together into Effect Manager; the PNG is the thumbnail.
2. Before installing, remove an older ExprPedal: Effect Manager does not replace an effect with the same ID.
3. Flash DialUp CFW **5.91 or newer** — the stock firmware has no hook that applies the pedal value to another effect's knob.
4. Add ExprPedal to a free slot and **turn the effect on** (page 1, On/Off). A bypassed effect controls nothing.
5. Select the target slot and knob (see below), then move the expression pedal. The target knob redraws on screen as it moves.
6. If the pedal hangs: power off, hold the left knob, power on, All Initialize, footswitch.

Hardware wiring (TRS jack, ADC pins, diode/resistor): see [docs/HARDWARE_MOD.md](docs/HARDWARE_MOD.md).

## Knobs

The user interface shows six parameters. Values below are the numbers you see on the pedal.

| Knob | What it does |
|---|---|
| Slot | Target effect slot **1..6** (the internal code uses 0..5). |
| Knob | Target knob **Knob1..Knob9**. Knob1 writes OS parameter 2, Knob2 -> 3, ... Knob9 -> 10 (parameter 0 is on/off). |
| Min | Pedal floor, 0..100 %. Heel position (or the lowest point) maps here. |
| Max | Pedal ceiling, 0..100 %. Default 100. Toe position maps here. |
| Smooth | Slew-rate: 0 = staircase, 1 = ~0.1 s full travel, 7 = ~0.26 s, 20 = ~2 s. Symmetric, no snap. |
| Curve | 0 Lin, 1 Log, 2 RLog, 3 S, 4 reverse S, 5 Exp, 6 reverse Exp — all stay inside Min/Max. |
| Bias | Shifts the centre of any curve: 50 neutral, <50 faster at start, >50 slower at start. |

### How it works

- The expression pedal is read from the battery ADC at 62.5 Hz (DialUp hook). The ZDL filters it and draws one of eight LCD frames — the animation is smooth and independent of parameter writes.
- The ZDL publishes its settings at `0xC00F18A0` once per 88 audio blocks (62.5 Hz, matching the ADC rate) and never calls firmware. The `dialup-expr` hook in the UI task applies the value with `FX_PARAM_DESC -> SEM_PEND -> FX_SET_PARAM -> SEM_POST -> UI_REFRESH -> EVENT_POST`, throttled to 1 of 8 ticks (~8 Hz). A non-blocking semaphore keeps the button queue responsive.
- Calling firmware from the ZDL audio callback crashes the pedal on selection of an effect; the UI task is the same context used by the stock SysEx 0x31 handler.

## Building from source

Apart from the TI C6000 CGT 8.5.0.LTS compiler, everything is here: `effects/exprpedal/`, shared headers in `effects/include/`, the ZDL linker and screen helpers in `toolchain/zdl/` (from ZoomMultistompZDL, MIT, with our fixes).

1. Install TI CGT 8.5.0.LTS (part of Code Composer Studio). If it is not in the default location, set `TI_CGT_C6000` in `paths.py`.
2. Run `python effects/exprpedal/build.py` — it writes `ExprPedal.ZDL` and `ExprPedal.png` into the root. `ZDL_OUT` changes the folder.

## History

See CHANGELOG.md for versions and test builds.

## Related Zoom MS projects

- [DialUp CFW](https://github.com/Senty3kat/dialup5-cfw) — custom firmware with the merged `dialup-expr` hook required by this effect.
- [Zoom MS emulator](https://github.com/Senty3kat/zoom-ms-emulator) — C674x emulator for firmware, UI, audio and USB debugging.
- [Vocowder ZDL](https://github.com/Senty3kat/Vocowder-ZDL-MS70CDR), [XDuck ZDL](https://github.com/Senty3kat/XDuck-ZDL-MS70CDR), [sForm ZDL](https://github.com/Senty3kat/sForm-ZDL-MS70CDR) — other effects for MS-70CDR.
- [Doom CFW](https://github.com/Senty3kat/zoom-ms-doom-cfw) — Doom running on the same hardware.

## License

MIT. The ZDL toolchain is MIT as well (ZoomMultistompZDL).

---

# ExprPedal 0.37 (Русский)

Контроллер педали экспрессии для Zoom MS-70CDR (прошивка 2.10, DialUp CFW 5.91+). Эффект позволяет внешней педалью управлять **любой ручкой любого эффекта** в цепочке. Во время движения педали на экране рисуется анимированное изображение педали.

Версия 0.29: ZDL-файл лежит в корне репозитория, исходники — в `effects/`. Номер эффекта 517, категория Dynamics. Работает с объединённым хуком `dialup-expr` из DialUp CFW 5.91; сам ZDL не вызывает прошивку.

![ExprPedal на экране MS-70CDR](docs/screen.png)

## Установка

1. Скопируй `ExprPedal.ZDL` и `ExprPedal.png` рядом в Effect Manager; PNG — превью эффекта.
2. Перед установкой удали старый ExprPedal: Effect Manager не заменяет эффект с тем же номером.
3. Прошей DialUp CFW **5.91 или новее** — в стоковой прошивке нет хука, который применяет значение педали к ручке другого эффекта.
4. Поставь ExprPedal в свободный слот и **включи эффект** (страница 1, On/Off). Выключенный эффект ничем не управляет.
5. Выбери целевой слот и ручку (см. ниже), по двигай педалью. Ручка на целевом эффекте будет вращаться вместе с ней.
6. Если педаль зависла: выключи питание, зажми левую ручку, включи питание, выбери All Initialize, нажми футсвич.


Аппаратная распайка (TRS-гнездо, пины АЦП, диод/резистор): см. [docs/HARDWARE_MOD.md](docs/HARDWARE_MOD.md).

## Ручки

Интерфейс показывает шесть параметров. Ниже — значения, которые видны на педали.

| Ручка | Что делает |
|---|---|
| Slot | Целевой слот эффекта **1..6** (в коде используется 0..5). |
| Knob | Целевая ручка **Knob1..Knob9**. Knob1 пишет параметр 2, Knob2 — 3, …, Knob9 — 10 (параметр 0 — on/off). |
| Min | Нижняя граница педали, 0..100 %. Сюда приходит положение пятки. |
| Max | Верхняя граница педали, 0..100 %, по умолчанию 100. Сюда приходит положение носка. |
| Smooth | Сглаживание 0..20, по умолчанию 1. Чем больше — тем медленнее ход. |
| Curve | 0 Lin, 1 Log, 2 RLog, 3 S, 4 обратная S, 5 Exp, 6 обратная Exp — все внутри Min/Max. |
| Bias | Сдвиг центра любой кривой: 50 — нейтрально, меньше — быстрее в начале, больше — медленнее. |

### Как это работает

- Педаль читается через АЦП батареи с частотой 62,5 Гц (хук DialUp). ZDL сглаживает значение и рисует один из восьми кадров на ЖК — анимация плавная и не зависит от записи параметра.
- ZDL публикует настройки по `0xC00F18A0` раз в 88 аудиоблоков (62,5 Гц, как опрос АЦП) и не вызывает прошивку. Хук `dialup-expr` в UI-задаче применяет значение через `FX_PARAM_DESC -> SEM_PEND -> FX_SET_PARAM -> SEM_POST -> UI_REFRESH -> EVENT_POST`, не чаще 1 раза в 8 тиков (~8 Гц). Неблокирующий семафор не забивает очередь кнопок.
- Вызов прошивки из аудио-колбэка ZDL приводит к крашу при выборе эффекта; UI-задача — тот же контекст, что и у стокового обработчика SysEx 0x31.

## Сборка из исходников

Кроме компилятора TI C6000 CGT 8.5.0.LTS всё лежит в репозитории: `effects/exprpedal/`, общие заголовки в `effects/include/`, линкер ZDL и помощники экрана в `toolchain/zdl/` (из ZoomMultistompZDL, MIT, с нашими исправлениями).

1. Установи TI CGT 8.5.0.LTS (входит в Code Composer Studio). Если он не в стандартном месте, укажи `TI_CGT_C6000` в `paths.py`.
2. Запусти `python effects/exprpedal/build.py` — он пишет `ExprPedal.ZDL` и `ExprPedal.png` в корень. Папку можно изменить переменной `ZDL_OUT`.

## История

См. CHANGELOG.md — там записаны все версии, включая тестовые.

## Другие проекты по Zoom MS

- [DialUp CFW](https://github.com/Senty3kat/dialup5-cfw) — кастомная прошивка с объединённым хуком `dialup-expr`, который нужен этому эффекту.
- [Эмулятор Zoom MS](https://github.com/Senty3kat/zoom-ms-emulator) — эмулятор C674x для отладки прошивки, UI, аудио и USB.
- [Vocowder ZDL](https://github.com/Senty3kat/Vocowder-ZDL-MS70CDR), [XDuck ZDL](https://github.com/Senty3kat/XDuck-ZDL-MS70CDR), [sForm ZDL](https://github.com/Senty3kat/sForm-ZDL-MS70CDR) — другие эффекты для MS-70CDR.
- [Doom CFW](https://github.com/Senty3kat/zoom-ms-doom-cfw) — Doom на том же железе.

## Лицензия

MIT. Тулчейн ZDL тоже MIT (ZoomMultistompZDL).
