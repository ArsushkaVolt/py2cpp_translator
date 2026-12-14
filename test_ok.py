# Пример программы на подмножестве Python для трансляции в C++
# Моделирует расчёт суммы ряда, проверку условий и работу функций

def calc_step(acc: int, k: int, bonus: float):
    term = acc + k * 2
    if term > 20 and not (k == 0):
        return term + bonus
    else:
        return term - 1

def count_even_steps(limit: int):
    idx = 1
    even_cnt = 0
    while idx <= limit:
        rem = idx % 2
        if rem == 0 or idx == 1:
            even_cnt = even_cnt + 1
        idx = idx + 1
    return even_cnt

def check_threshold(val: float, min_ok: float):
    flag = True
    if val < min_ok:
        flag = False
    return flag and not False

# Инициализация глобальных переменных
total = 0
step = 1
max_steps = 6
scale = 1.5

# Основной цикл накопления значения
while step <= max_steps:
    if step % 2 == 0:
        total = total + step * 3
    else:
        total = total + step
    step = step + 1

# Вызов функций и вычисление производных величин
weighted = calc_step(total, max_steps, scale)
steps_found = count_even_steps(max_steps)
is_valid = check_threshold(weighted, 15.0)

# Проверка итоговых условий и вывод результатов
if is_valid and steps_found >= 3:
    print(total)
    print(weighted)
    print(steps_found)
    print(is_valid)
else:
    fallback = -1
    print(fallback)

# Дополнительная проверка цикла с ветвлением внутри блока
counter = 3
acc_check = 0
while counter > 0:
    if counter == 2:
        acc_check = acc_check + 10
    else:
        acc_check = acc_check + 2
    counter = counter - 1

# Финальный вывод контрольной суммы
final_ratio = acc_check / 2
print(acc_check)
print(final_ratio)
print(True or False)
