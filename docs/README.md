# X676B · Документация / Documentation

[English](../README.md) · [Русский](../README.ru.md)

| Русский | English |
| --- | --- |
| [Поддержка устройств и привязка драйверов](compatibility.md) | [Hardware support and driver bindings](compatibility.md) |
| [microSD и настройка MSDC1](hardware/sd-card-msdc1.md) | [microSD and MSDC1 setup](hardware/sd-card-msdc1.md) |
| [USB, консоль и доступ к UFS](hardware/usb.md) | [USB, console and UFS access](hardware/usb.md) |
| [Дисплей AMOLED](hardware/display.md) | [AMOLED display](hardware/display.md) |
| [Кнопки громкости](hardware/buttons.md) | [Volume buttons](hardware/buttons.md) |
| [Тактирование](hardware/clocks.md) | [Clock controller](hardware/clocks.md) |
| [Карта памяти](hardware/memory-map.md) | [Memory map](hardware/memory-map.md) |
| [Инженерные решения](decisions/README.md) | [Design decisions](decisions/README.md) |
| [Методика исследования](reverse-engineering/README.md) | [Hardware research methods](reverse-engineering/README.md) |

## microSD

Начиная с v267 контроллер MSDC1 определяет карту без ручной настройки регистров.
Материалы о предыдущих сборках сохранены для разбора истории драйвера.

Since v267, MSDC1 detects the card without manual register setup.
Earlier experiments are retained as driver development history.
