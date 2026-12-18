## **Mashka's laaaaynguage: язык для веселья**

Перед вами реализация авторского языка программирования на C со своей грамматикой, лексером, парсером, AST,
оптимизатором и кодогенератором в ассемблер для своей же виртуальной машины.

## **Лексика языка**

Все, что нужно знать, чтобы написать свою первую программу на Mashka's laaaaynguage.

### С чего начинается программа

Любая программа состоит из главного блока `main ... craft` и, при необходимости, объявлений функций. Все за
пределами главного блока исполняться не будет.

```text
main
    slay(42);
craft
```

`slay(42);` - печать числа 42. Все находящееся между `main` и `craft` выполняется сверху вниз.

### Переменные

Переменные "объявляются" при первом использовании. Поддерживаются локальные переменные в функциях
Переменная с названием "x" в одной функции и переменная с названием "x" в другой между собой имеют сходство
только в названии. Присваивание записывается через `plusminus`:

```text
main
    x plusminus 10;
    y plusminus x + 5;
    slay (y);
craft
```

Правила дял переменных: английские буквы, цифры и `_`, однако первым символом в названии цифра быть не
может. Длина - до 63 символов. Всего в программе допускаются до 64 переменных. Все значения имеют тип
`double`.

### Арифметика

Пример возможных арифметических операций:

```text
main
    a plusminus 2 + 3 * 4;
    b plusminus (2 + 3) * 4;
    c plusminus 2 ^ 10;
    d plusminus -a;
    slay (a); slay (b); slay (c); slay (d);
craft
```

Доступны `+`, `-`, `*`, `/`, `^`, унарные `+` и `-`, скобки. Числа можно писать с точкой: `6.7`.

### Ввод и вывод

'hvat' читает число с ввода, `slay(...)` печатает значение:

```text
main
    n plusminus hvat;
    slay (n);
craft
```

Эта программа попросит вас ввести число и выведет введенное вами значение.
`hvat` - выражение, поэтому его можно использовать внутри арифметических операций, как одно из слагаемых:
`n plusminus hvat + 1;`.

### Сравнения

| хотим | как написать |
|---|---|
| a < b | a nedosol b |
| a > b | a peresol b |
| a <= b | a nedosol_ladno b|
| a >= b | a peresol_ladno b|
| a == b | a v_samiy_raz b|
| a != b | a ne_v_tot_posol b|

Сравнения возвращают `1` при истине и `0` при лжи

### Условия

Условный оператор записывается так:

```text
chem_<все_что_вашей_душе_угодно>_if (условие) navoz
    ...
zavoz
```

Между `chem_` и `_if` можно вписать что угодно - это просто забава, берущая корни у знаменитого прикола
среди программистов "чем дальше в лес, if else if else...". Главное, чтобы префикс и суффикс совпадали.

Ветка `else` пишется после `zavoz`:

```text
main
    x plusminus hvat;
    chem_kak_to_tak_if (x v_samiy_raz 0) navoz
        slay(0);
    zavoz

    else navoz
        slay(1);
    zavoz
craft
```

`navoz ... zavoz` - границы, группирующие операторы.

### Цикл while

```text
kruti_<все_что_вашей_душе_угодно>_baraban (условие) navoz
    ...
zavoz
```

Аналогично if, между `kruti` и `baraban` можно писать любые приколы или не писать вовсе ничего

Пример - печать чисел от 5 до 1:

```text
main
    x plusminus 5;

    kruti_xz_chto_baraban (x peresol 0) navoz
        slay(x);
        x plusminus x - 1;
    zavoz
craft
```

Условие проверяется перед каждой итерацией. Как только оно станет ложным, цикл завершится.

### Функции

Функция объявляется так:

```text
shaman_<имя>_vstanem (параметры) navoz
    ...
zavoz
```

Пример - функция сложения:

```text
main
    slay(add(2, 3));
craft

shaman_add_vstanem (a, b) navoz
    otvali a + b;
zavoz
```

Внутри функции результат возвращается через `otvali выражение;`. Если функция доходит до `zavoz` без
`otvali`, она вернёт `0`. Пустой `otvali;` тоже возвращает `0`.

Параметры разделяются запятыми. Вызов осуществляется по имени функции: `add (2, 3)`.

### Комментарии

Комментарий начинается с `ne podglyadivai` и продолжается до конца строки:

```text
main
    slay(1);
    ne podglyadivai slay(2);
    slay(3);
craft
```

Напечатается `1`, затем `3`. Строка с комментарием полностью пропускается.

### Остановка программы

`kirdik;` останавливает выполнение:

```text
main
    slay(1);
    kirdik;
    slay(2);
craft
```

Напечатается только `1`.

## **Грамматика**

С полной грамматикой можно ознакомиться в [тут](grammar.txt).

## **Пример программы**

**Факториал.** Читает `n` с ввода и печатает `n!`:

```text
main
    n plusminus hvat;
    slay (factorial(n));
craft

shaman_factorial_vstanem (x) navoz
    chem_kruche_les_if (x v_samiy_raz 1) navoz
        otvali 1;
    zavoz

    else navoz
        otvali x * factorial(x - 1);
    zavoz
zavoz
```

Здесь `shaman_factorial_vstanem` - объявление функции с именем `factorial`, параметром `x` и блоком-телом.
`chem_kruche_les_if` - условный оператор, `v_samiy_raz` - это `==`. Ветка `else` содержит второй блок.
`otvali` внутри тела возвращает значение.

## **Дамп AST**

`ast_dump_dot` выгружает дерево в [Graphviz](https://graphviz.org/)-формате с разными цветами и формами узлов в зависимости от их типа.

Пример - дерево для `factorial.txt`:

![AST](data/ast.svg)

Дерево для `optimize.txt` **до** оптимизации:

![AST до оптимизации](data/ast_before.svg)

**После** прохода `optimize`:

![AST после оптимизации](data/ast_after.svg)

Дамп рисуется одной командой:

```bash
dot -Tpng data/ast.dot -o data/ast.svg
```

## **Запуск программы**

Нужны компилятор C++ и [Graphviz](https://graphviz.org/). Исходник берётся из `data/....txt`, результаты складываются в `data/`.

```bash
g++ main.cpp frontend/src/tokens.cpp frontend/src/parser.cpp frontend/src/ast.cpp middlend/src/optimize.cpp backend/src/asm_writer.cpp backend/src/codegen.cpp -Ifrontend/src -Imiddlend/src -Ibackend/src -o language.exe
.\language.exe
```
На выходе:

* `data/ast.dot` - дерево разбора до оптимизации
* `data/ast_optimize.dot` - оно же после свёртки констант
* `data/code.asm` - сгенерированный код на ассемблере

## **Итог**

Проект написан в учебных и развлекательных целях. При нахождении багов просьба писать в разделе [Issues](https://github.com/molushkax/mashka/issues).
Приятного кодинга)
