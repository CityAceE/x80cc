ЗООПАРК (ZOO) -- исходники на Си
=================================

Игра «Зоопарк» для «Специалиста» из «Моделиста-Конструктора» № 5–6 за 1990 год
(программа -- Филиппов, мультипликация -- Переверзев, 1988), восстановленная
дизассемблированием и переведённая на Си. Ассемблерных вставок нет. Из этих
исходников собраны образы архива ZOO_1990_x80cc.zip.

Компилятор -- x80cc (C23 для 8080) 0.11.0; для MSX и Master System нужна 0.11.0,
для остальных машин хватит r1709.
Тексты в исходниках -- в UTF-8, в образ идут в КОИ-7 (-fexec-charset=KOI-7).


ФАЙЛЫ
-----

  zoo.c              вся логика игры, одна на все машины
  zoo_data.c/.h      графика, авторские лабиринты 24x16, демо, тексты
  mazes_256x192.c/.h лабиринты 16x12 для экранов 256 точек и их демо
  font_koi7.c/.h     шрифт ПЗУ «Специалиста» (знаки 20h-7Fh)
  plat.h             что игра берёт у машины
  plat_keys.h        общие клавиши и экран помощи советских машин

  plat_spec.c        «Специалист»: экран 9000h, подпрограммы ПЗУ Монитора
  mon_soft.c/.h      подпрограммы Монитора «Специалиста» на Си -- для машин,
                     где экран «Специалиста» показан точка в точку
  hw512.h            их машинная часть:
  hw512_vector.c       «Вектор-06Ц», режим 512x256
  hw512_korvet.c       ПК8020 «Корвет»

  plat_gfx256.c      машины с экраном 256 точек: теневой буфер, текст, клавиши
  hw.h               их машинная часть и константы скорости:
  hw_zx.c              ZX Spectrum 48 / 128
  hw_vector.c          «Вектор-06Ц», 256x256
  hw_pk8000.c          ПК8000
  hw_lviv.c            «Львов»
  hw_msx.c             MSX (картридж)
  hw_sms.c             Sega Master System (картридж с ОЗУ)


СБОРКА
------

Общие ключи: -O2 -fexec-charset=KOI-7. Файлы:

  «Специалист» 24x16  --target=specialist        zoo.c zoo_data.c plat_spec.c
  «Специалист» 16x12  --target=specialist -DZOO_SMALL
                      zoo.c zoo_data.c plat_spec.c mazes_256x192.c
  «Вектор» 512        --target=vector -DZOO_BIG -DZOO_MON_SOFT
                      zoo.c zoo_data.c font_koi7.c plat_spec.c mon_soft.c hw512_vector.c
  «Корвет» 24x16      --target=korvet -DZOO_BIG -DZOO_MON_SOFT
                      zoo.c zoo_data.c font_koi7.c plat_spec.c mon_soft.c hw512_korvet.c
  «Корвет» 16x12      --target=korvet -DZOO_SMALL -DZOO_MON_SOFT
                      zoo.c zoo_data.c font_koi7.c plat_spec.c mon_soft.c mazes_256x192.c hw512_korvet.c
  ZX 48, ZX 128       --target=zx, --target=zx128
                      zoo.c zoo_data.c mazes_256x192.c font_koi7.c plat_gfx256.c hw_zx.c
  «Вектор» 256        --target=vector    ... plat_gfx256.c hw_vector.c
  ПК8000              --target=pk8000    ... plat_gfx256.c hw_pk8000.c
  «Львов»             --target=lviv      ... plat_gfx256.c hw_lviv.c
  MSX                 --target=msx       ... plat_gfx256.c hw_msx.c
  Master System       --target=sms -DZOO_SHADOW_AT=0x8000 ... plat_gfx256.c hw_sms.c,
                      затем файл дополнить байтами FFh до 64 КБ

  MSX и Master System -- с x80cc 0.11.0. У Master System 8 КБ ОЗУ, а теневой буфер
  экрана сам по себе 8 КБ: он -- в ОЗУ картриджа на 8000h, которое включает маппер
  Sega; эмуляторы дают маппер картриджу больше 32 КБ, отсюда 64 КБ. Экран -- из
  плиток видеочипа: их 448 на 768 клеток, клетки с одинаковой картинкой делят одну.

  (... -- zoo.c zoo_data.c mazes_256x192.c font_koi7.c, как у ZX.)

Пример:

  x80cc --target=zx -O2 -fexec-charset=KOI-7 -o zoo_zx.tap zoo.c zoo_data.c
        mazes_256x192.c font_koi7.c plat_gfx256.c hw_zx.c

Скорость каждой машины подогнана к «Специалисту» константами задержки такта
(HW_DELAY_MUL/SUB в hw.h, HW512_DELAY_MUL/SUB в hw512.h), замеренными в Emu80
для x80cc r1720. Другая ревизия компилятора может их немного сдвинуть.
