# Expression pedal mod for Zoom MS-70CDR (Russian / English)

This is the hardware modification that makes ExprPedal work: an external
expression pedal is wired into the battery ADC input of the MS-70CDR. No
firmware change is needed for the wiring itself - the `dialup-expr` hook in
DialUp CFW reads the ADC and publishes the value at `0xC00EF7BB`.

![Tip wired to ADC pin 3](pin3.jpg)

*Photo: the yellow arrow marks **Pin 3 (AIN)** of the ADC chip where the Tip wire is soldered.*

![GND pad on the small board next to the input jack](gnd_power.jpg)

*Photo: on the small board next to the input jack, both pads are marked — the red "+" is +3.3 V and the black dot with "GND" is ground. These are the points where the Ring (+3.3 V) and Sleeve (GND) wires are soldered.*

---

## Russian

### Что нужно

- Гнездо TRS 6.35 мм (1/4") или 3.5 мм. Размыкатель (normalling switch)
  **не обязателен** — рабочий экземпляр смонтирован без него.
- Стандартная педаль экспрессии 10–50 кОм (Boss EV-5, Roland, M-Audio EX-P и т.п.).
- Тонкие провода (МГТФ, AWG 28–30), диод и резистор 100 Ом.
- Мультиметр для прозвонки.

### Куда паять

Микросхема **ADC081S021CIMF**, корпус SOT-23-6, расположена рядом с батарейным
отсеком (8-ногий чип слева от батареи, рядом с резисторной сборкой 0603):

```
          +---+---+
   VA  (1)| o     |(6) VDD (3.3 V)
  GND  (2)|       |(5) CS  (GPIO 42)
  IN+  (3)|       |(4) SCLK
          +-------+
```

**Рабочая распайка (подтверждена на железе):**

- **Tip (кончик)** гнезда → **Pin 3 (IN+ / AIN)** чипа ADC081S021 —
  напрямую, без последовательного резистора 1 кОм.
- Между **AIN (Pin 3)** и **VDD (Pin 6)** — диод с последовательным
  резистором **100 Ом** (защита от перенапряжения; в нормальном режиме диод
  закрыт и 100 Ом не влияют на сигнал).
- **Ring (кольцо)** → **+3.3 В**, **Sleeve (гильза)** → **GND**. На рабочем
  экземпляре они подпаяны к контактным площадкам на маленькой плате рядом со
  входным джеком, где уже разведены GND и 3.3 В (не к ножкам чипа).

Важно: «Ring → GND, Sleeve → GND» — старая ошибочная заметка. Оба контакта
не могут идти на землю. Для педалей с обратной полярностью (Line6, Yamaha)
Tip и Ring меняются местами.

### Почему это работает

- Прошивка опрашивает АЦП батареи; хук `dialup-expr` забирает готовый байт и
  пишет его по адресу `0xC00EF7BB` (B14[115]).
- ZDL-эффект читает `*(volatile uint8_t*)0xC00EF7BB` и управляет(target
  knob) через `fx_set_param` в UI-задаче.
- Опрос АЦП идёт на 62,5 Гц (патч `adcfast`), поэтому педаль реагирует без
  заметной задержки.
- Питание — от БП 9 В или USB 5 В. На батарейные клеммы педаль вешать
  нельзя: при питании от 9 В там около 5 В.

### Проверка

1. Прозвонить мультиметром: Tip → Pin 3, Ring → +3.3 В, Sleeve → GND.
2. Включить педаль с прошивкой DialUp CFW 5.91+ и ZDL `ExprPedal.ZDL`,
   загрузить эффект в слот и включить его.
3. Покачать педаль — анимация на LCD и выбранная ручка должны двигаться
   вместе с ней. В эмуляторе то же самое проверяется ключом `-adc NNN`.

### Статус

Рабочая связка: **ExprPedal 0.40m + DialUp CFW 5.92/5.93** с распайкой выше.

---

## English

### What you need

- A TRS jack, 6.35 mm (1/4") or 3.5 mm. A normalling switch is **not
  required** — the working unit was soldered without one.
- A standard 10–50 kOhm expression pedal (Boss EV-5, Roland, M-Audio EX-P, etc.).
- Thin wire (MGTF, AWG 28–30), a diode and a 100 Ohm resistor.
- A multimeter for continuity checks.

### Wiring

The **ADC081S021CIMF** chip (SOT-23-6) sits next to the battery compartment,
to the left of the batteries near the 0603 resistor array:

```
          +---+---+
   VA  (1)| o     |(6) VDD (3.3 V)
  GND  (2)|       |(5) CS  (GPIO 42)
  IN+  (3)|       |(4) SCLK
          +-------+
```

**Verified working wiring:**

- **Tip** → **Pin 3 (IN+ / AIN)** of the ADC081S021, directly, with no
  series 1 kOhm resistor.
- A diode in series with a **100 Ohm resistor** between **AIN (Pin 3)** and
  **VDD (Pin 6)** — overvoltage protection. The diode is off during normal
  operation, so the 100 Ohm resistor does not affect the signal.
- **Ring** → **+3.3 V**, **Sleeve** → **GND**. On the working unit they are
  soldered to the GND and 3.3 V pads on the small board next to the input
  jack, not to the chip pins.

Note: an old note saying "Ring → GND, Sleeve → GND" is wrong; both contacts
cannot go to ground. For reverse-polarity pedals (Line6, Yamaha), swap Tip
and Ring.

### How it works

- The firmware polls the battery ADC; the `dialup-expr` hook takes the byte
  and publishes it at `0xC00EF7BB` (B14[115]).
- The ZDL reads `*(volatile uint8_t*)0xC00EF7BB` and moves the selected knob
  through `fx_set_param` in the UI task.
- ADC polling runs at 62.5 Hz (`adcfast` patch), so the response is smooth.
- Power comes from a 9 V adapter or USB 5 V. Do not attach the pedal to the
  battery terminals: they carry about 5 V when powered from 9 V.

### Check

1. Continuity: Tip → Pin 3, Ring → +3.3 V, Sleeve → GND.
2. Run DialUp CFW 5.91+ with `ExprPedal.ZDL`, add the effect to a slot and
   turn it on.
3. Move the pedal: the LCD animation and the selected knob must follow it.
   In the emulator the same input is simulated with `-adc NNN`.

### Status

Verified combination: **ExprPedal 0.40m + DialUp CFW 5.92/5.93** with the
wiring above.
