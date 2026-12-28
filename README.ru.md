# U-Boot · Infinix Note 12 Pro (X676B)

[English](README.md) · [Русский](README.ru.md) · [Релизы](https://github.com/mnnoee/u-boot-mtk-g99/releases) · [Документация](docs/README.md)

Порт U-Boot 2025.10-rc5 для Infinix X676B с MediaTek Helio G99 (MT6789). Заменяет LK на этапе загрузки и предоставляет консоль для запуска Linux, работы с накопителями и диагностики устройства.

> [!IMPORTANT]
> Образ предназначен для X676B. Другие модели на Helio G99 не проверялись. Для них могут отличаться питание, разводка платы и формат загрузчика.
>
> В образе нет ядра и корневой файловой системы. Для запуска Linux подготовьте их отдельно. Неверный образ загрузчика может сделать устройство незагружаемым. До установки сохраните оригинальный LK и убедитесь, что сможете его восстановить.

## Образ v270

[Скачать образ и SHA256SUMS](https://github.com/mnnoee/u-boot-mtk-g99/releases/tag/x676b-v270)

Файл `uboot-lk-x676b-v270.img` упакован в контейнер LK. Положите оба файла в один каталог и проверьте контрольную сумму.

```sh
sha256sum -c SHA256SUMS
```

Встроенное окружение запускает консоль USB CDC ACM и сканирует UFS. Автоматический запуск установленной ОС не настроен. Сборка и содержимое контейнера проверены. Этот выпуск ещё не проходил проверку загрузки на телефоне.

## Что работает на X676B

| Подсистема | Проверено на устройстве |
| --- | --- |
| [microSD](docs/hardware/sd-card-msdc1.md) | MSDC1 определяет карту. Проверено на v267 с картой SD 3.0, 116,5 ГиБ, 50 МГц, 4 бита. |
| [USB](docs/hardware/usb.md) | Консоль CDC ACM, fastboot и режим накопителя UMS |
| UFS 2.2 | Доступ к внутренней памяти через SCSI |
| [AMOLED](docs/hardware/display.md) | Текстовый вывод на встроенный дисплей 1080 × 2400 |
| [Кнопки](docs/hardware/buttons.md) | Увеличение и уменьшение громкости |

### Проверка из консоли

Вставьте microSD до включения телефона. Откройте последовательный порт USB CDC ACM и выполните команды в консоли U-Boot. Они не записывают данные на накопители.

```text
version
mmc list
mmc rescan
mmc info
```

В выводе `mmc info` проверьте ёмкость, режим и ширину шины. Обнаружение карты и загрузка Linux с неё — разные проверки.

## Сборка из исходников

Потребуются GNU Make, компилятор C для системы сборки, кросс-компилятор AArch64 GNU, Python 3, Bison, Flex, dtc и заголовки OpenSSL.

```sh
git clone --branch mt6789-stable https://github.com/mnnoee/u-boot-mtk-g99.git
cd u-boot-mtk-g99
export CROSS_COMPILE=aarch64-linux-gnu-
make mt6789_infinix_x676b_defconfig
make -j"$(nproc)"
```

Результат `u-boot.bin` содержит загрузчик без обёртки LK. Для упаковки установите модуль Python `liblk` и используйте копию оригинального `lk_a.img` от своего X676B. Сценарий заменяет компонент `lk` и сохраняет остальные компоненты контейнера.

```sh
python3 gimme-uboot.py lk_a.img u-boot.bin uboot-lk-x676b.img
sha256sum uboot-lk-x676b.img
```

## Исходники и документация

- [Defconfig](configs/mt6789_infinix_x676b_defconfig) · [Device tree](arch/arm/dts/mt6789-infinix-x676b.dts) · [Окружение U-Boot](board/mediatek/mtk-phone.env)
- [Аппаратная совместимость](docs/compatibility.md) · [Инженерные решения](docs/decisions/README.md)
- [Linux 7.4 для X676B](https://github.com/mnnoee/linux-mainline-mt6789-x676b/tree/x676b-7.4)
- [Исходный форк](https://github.com/ellyq/u-boot-mtk-g99) · [U-Boot README](README.u-boot) · [Лицензирование](Licenses/README)
