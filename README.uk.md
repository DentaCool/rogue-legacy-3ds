# Rogue Legacy для New Nintendo 3DS

Неофіційний нативний порт **Rogue Legacy** (Cellar Door Games, 2013) на New
Nintendo 3DS, зі стереоскопічним 3D і грою на двох екранах. Написаний на C++ за
офіційним [відкритим кодом Rogue Legacy 1](https://github.com/flibitijibibo/RogueLegacy1).

[In English](README.md) · **[Підготувати файли гри](https://dentacool.github.io/rogue-legacy-3ds/)** · [Релізи](../../releases)

<p align="center">
  <img src="docs/images/courtyard.png" width="24%" alt="Двір перед замком">
  <img src="docs/images/castle.png" width="24%" alt="Замок">
  <img src="docs/images/forest.png" width="24%" alt="Ліс">
  <img src="docs/images/tower.png" width="24%" alt="Вежа">
</p>
<p align="center">
  <img src="docs/images/dungeon.png" width="24%" alt="Підземелля">
  <img src="docs/images/boss.png" width="24%" alt="Бій із босом">
  <img src="docs/images/shop.png" width="24%" alt="Магазин коваля">
  <img src="docs/images/heirs.png" width="24%" alt="Вибір спадкоємця">
</p>

> **Потрібна власна копія гри**, наприклад зі Steam. У порті немає картинок,
> звуків і музики гри.

## Встановлення

Потрібна **New** 3DS або **New** 2DS, на якій запускається homebrew (Luma3DS і
Homebrew Launcher). Старіші моделі 3DS і 2DS не підтримуються.

1. На комп'ютері відкрийте **[конвертер](https://dentacool.github.io/rogue-legacy-3ds/)** і виберіть папку, куди
   встановлено Rogue Legacy. Це триває кілька секунд і відбувається прямо в
   браузері: файли гри нікуди не надсилаються.
2. Збережіть zip і розпакуйте його в корінь SD-картки. Порт уже всередині. Має
   вийти `3ds/rogue-legacy/rogue-legacy.3dsx`, а поруч папка `assets`.
3. Поставте гру в головне меню: відкрийте **FBI**, виберіть *Remote Install → Scan
   QR Code* і відскануйте код нижче. Або встановіть через FBI файл
   `3ds/rogue-legacy/rogue-legacy.cia` з SD-картки. (Без цього **Rogue Legacy 3DS**
   запускається і з Homebrew Launcher.)

<p align="center">
  <img src="web/qr.png" width="180" alt="QR-код rogue-legacy.cia для FBI">
  &nbsp;&nbsp;
  <img src="docs/images/banner.png" width="300" alt="Банер у головному меню">
</p>

**Щоб оновитись**, скопіюйте нову папку `3ds` з [релізів](../../releases) поверх
старої і так само встановіть новий `.cia`. Прогрес лежить у `3ds/rogue-legacy/save.txt`, не видаляйте його.

## Що є

- На верхньому екрані гра, на нижньому мапа, здоров'я, мана, золото і списки в магазинах.
- Стереоскопічне 3D з кількома режимами глибини (в налаштуваннях); силу задає повзунок.
- 60 FPS у більшості кімнат. З 3D у дворі й вежі буває близько 50.
- Вісім мов. Української поки немає, але вона в планах.
- Чіт-меню й лічильник FPS, якщо захочеться.

## Керування

| Кнопка | Дія |
|---|---|
| Circle Pad / хрестовина | Рух, вгору: говорити й відкривати |
| B | Стрибок (вниз + B: зістрибнути крізь платформу) |
| Y | Удар |
| A | Закляття |
| L | Вміння класу |
| ZL / ZR | Ривок ліворуч / праворуч, якщо є руна |
| Select | Мапа |
| Start | Пауза (далі X: чіти, Select: налаштування) |
| Сенсорний екран | Наблизити або віддалити |

## Стан порту

Гру можна пройти від першого спадкоємця до New Game+: замок і чотири зони,
вороги, боси й реванші, маєток, спорядження й руни, класи, риси й особливі кімнати.

Ще бракує або відрізняється: картинки в титрах, картка героя в паузі, лічильники
на вміннях маєтку, опція quick drop, екран відкриття останнього класу й кілька
звуків у меню та сценах.

**Щось зламалось?** Створіть [issue](../../issues) і додайте
`3ds/rogue-legacy/log.txt`, там часто видно причину. Папку `assets` не додавайте.

## Збірка, кредити, ліцензія

Інструкції зі збірки та повний список подяк є в [англійському README](README.md#build-it-yourself).
Коротко: гру створила **Cellar Door Games**, відкритий код опублікував **Ethan
Lee**, порт на C++ для Miyoo, з якого виріс цей, зробив **misotrap**.

Rogue Legacy належить Cellar Door Games. Проєкт некомерційний, як і вимагає
[ліцензія](LICENSE.md), і не пов'язаний із Cellar Door Games чи Nintendo.
