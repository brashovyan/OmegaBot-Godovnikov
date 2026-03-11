#!/usr/bin/env python3
from smbus import SMBus
import time
import sys

"""
В этом коде вас интересуют только импорты и функция move_robot
Функция принимает в себя направление движения: 
    1-вперед, 2-назад, 3-влево (крутится вокруг себя против часовой), 4-вправо (крутится вокруг себя по часовой), 5-стоп
    Скорость от 75 до 255
    Время от 0 до 25.5

Остальное это просто CLI для теста по SSH

Полезности:
    Влево на 90 градусов - 3 145 0.7 
    Вправо на 90 градусов - 4 135 0.7
    Влево на 45 градусов - 3 135 0.5
    Вправо на 45 градусов - 4 130 0.5
    Влево на 180 градусов - 3 145 1.3
    Вправо на 180 градусов - 4 135 1.3

    Минимальная скорость для движения вперед 75
    При повороте минимальная скорость 130 (иначе будет пробуксовывать/недостаточно мощности)
"""

def move_robot(direction, speed, duration) -> bool:
    """
    direction: 1-вперед, 2-назад, 3-влево, 4-вправо, 5-стоп
    speed: 0-255
    duration: время в секундах (максимум 25.5, 1 знак после запятой)
    """

    # Инициализация I2C
    try:
        bus = SMBus(1)
        addr = 0x8
    except Exception as e:
        sys.exit(1)
        return False
    
    # Преобразуем в числа
    try:
        direction = int(direction)
        speed = int(speed)
        duration = float(duration)
    except ValueError:
        return False
    
    # Проверка направления
    if direction not in [1, 2, 3, 4, 5]:
        return False
    
    # Проверка скорости
    if not 75 <= speed <= 255:
        return False
    
    # Проверка времени
    if not 0 <= duration <= 25.5:
        return False
    
    # Проверка на один знак после запятой
    if '.' in str(duration) and len(str(duration).split('.')[1]) > 1:
        return False

    # Конвертируем время в децисекунды (умножаем на 10)
    duration_ds = int(round(duration * 10))
    
    # Проверяем диапазон
    if not 0 <= duration_ds <= 255:
        return False
    
    # Подготавливаем данные: [скорость, время_в_децисекундах]
    data = [speed, duration_ds]
    
    try:
        # Отправляем: первый байт - команда, затем массив данных
        bus.write_i2c_block_data(addr, direction, data)
        return True
    except Exception as e:
        return False

def print_help():
    """Вывод справки"""
    print("\n" + "="*50)
    print("УПРАВЛЕНИЕ РОБОТОМ ЧЕРЕЗ КОНСОЛЬ")
    print("="*50)
    print("\nКоманды вводятся в формате: НАПРАВЛЕНИЕ СКОРОСТЬ ВРЕМЯ")
    print("\nНАПРАВЛЕНИЕ:")
    print("  1 - Вперед")
    print("  2 - Назад")
    print("  3 - Влево")
    print("  4 - Вправо")
    print("  5 - Стоп")
    print("\nСКОРОСТЬ: число от 0 до 255")
    print("ВРЕМЯ: число от 0 до 25.5 (максимум 1 знак после запятой)")
    print("\nПримеры команд:")
    print("  1 200 4    - Вперед со скоростью 200 на 4 секунды")
    print("  3 150 2.5  - Влево со скоростью 150 на 2.5 секунды")
    print("  5 0 0      - Остановка")
    print("\nСпециальные команды:")
    print("  help / h / ? - показать эту справку")
    print("  exit / q     - выход из программы")
    print("="*50 + "\n")

def main():
    print_help()
    
    while True:
        try:
            # Получаем ввод от пользователя
            user_input = input("\n👉 Введите команду: ").strip().lower()
            
            # Проверка на выход
            if user_input in ['exit', 'q', 'quit', 'выход']:
                print("👋 Программа завершена")
                break
            
            # Проверка на справку
            if user_input in ['help', 'h', '?']:
                print_help()
                continue
            
            # Пропускаем пустой ввод
            if not user_input:
                continue
            
            # Разбиваем строку на части
            parts = user_input.split()
            
            # Проверяем количество аргументов
            if len(parts) != 3:
                print("❌ Ошибка: нужно ввести 3 значения (направление скорость время)")
                print("   Пример: 1 200 4")
                continue
            
            # Преобразуем в числа
            try:
                direction = int(parts[0])
                speed = int(parts[1])
                duration = float(parts[2])
            except ValueError:
                print("❌ Ошибка: все значения должны быть числами")
                continue
            
            # Проверка направления
            if direction not in [1, 2, 3, 4, 5]:
                print("❌ Ошибка: направление должно быть 1, 2, 3, 4 или 5")
                continue
            
            # Проверка скорости
            if not 75 <= speed <= 255:
                print("❌ Ошибка: скорость должна быть от 75 до 255")
                continue
            
            # Проверка времени
            if not 0 <= duration <= 25.5:
                print("❌ Ошибка: время должно быть от 0 до 25.5 секунд")
                continue
            
            # Проверка на один знак после запятой
            if '.' in str(duration) and len(str(duration).split('.')[1]) > 1:
                print("❌ Ошибка: время должно иметь максимум 1 знак после запятой")
                print(f"   Например: {round(duration, 1)} (округлите до 1 знака)")
                continue
            
            # Отправляем команду
            move_robot(direction, speed, duration)
            
        except KeyboardInterrupt:
            print("\n👋 Программа прервана пользователем")
            break
        except Exception as e:
            print(f"❌ Непредвиденная ошибка: {e}")

if __name__ == "__main__":
    main()

