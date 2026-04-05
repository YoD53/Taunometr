#include <iostream>
#include <Windows.h> // GetAsyncKeyState
#include <chrono>    // Для точного измерения времени
#include <thread>    // sleep_for

using namespace std;
using namespace chrono;

// Глобальные переменные для управления таймером
bool is_running = false; // Флаг, показывающий, запущен ли таймер
bool is_paused = false;  // Флаг, показывающий, поставлен ли таймер на паузу

//  хранение времени
struct Time {
    int hours = 0;
    int minutes = 0;
    int seconds = 0;

    // сброс времени
    void reset() {
        hours = 0;
        minutes = 0;
        seconds = 0;
    }

    // форматирование вывода(слегка сам не понимаю)
    void display() {
        cout << (hours < 10 ? "0" : "") << hours << " Hour "
            << (minutes < 10 ? "0" : "") << minutes << " Min "
            << (seconds < 10 ? "0" : "") << seconds << " sec";
    }
    // сохранение предыдущего результата + переход на новую строчк
    void safe() {
        cout << (hours < 10 ? "0" : "") << hours << " Hour "
            << (minutes < 10 ? "0" : "") << minutes << " Min "
            << (seconds < 10 ? "0" : "") << seconds << " sec" << endl;
    }
};

// Объявляем объект времени глобально, чтобы им могли пользоваться и main, и таймер
Time current_time;

// Время, когда таймер был запущен или возобновлен
steady_clock::time_point start_time;
steady_clock::time_point end_pause;
steady_clock::time_point start_pause;

// Функция для отслеживания нажатия клавиш и управления таймером
void handle_input() {
    bool space_was_pressed_last_frame = false; // Чтобы обрабатывать только одно нажатие

    while (true) {
        // Проверка нажатия пробела
        if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
            if (!space_was_pressed_last_frame) { // Если пробел был нажат только что
                if (!is_running) { // Если таймер не запущен, запускаем его
                    is_running = true;
                    is_paused = false; // Убедимся, что он не на паузе
                    start_time = steady_clock::now(); // Запоминаем текущее время запуска/возобновления
                }
                else if (is_paused) { // Если таймер был на паузе, возобновляем
                    is_paused = false;
                    // Пересчитываем start_time, чтобы избежать варпа времени
                    // вычитываен уже прошедшее время во время паузы
                    steady_clock::time_point time_paused_until_now = steady_clock::now();
                    long long elapsed_paused_seconds = duration_cast<std::chrono::nanoseconds>(time_paused_until_now - start_pause).count();
                    // убираем прошедшие секунды
                    end_pause = steady_clock::now();
                    //start_time = end_pause - nanoseconds(elapsed_paused_seconds);
                    start_time = start_time + nanoseconds(elapsed_paused_seconds);
                }
                else { // Если таймер запущен и не на паузе, ставим на паузу
                    is_paused = true;
                    start_pause = steady_clock::now();
                }
                space_was_pressed_last_frame = true;
            }
        }
        else {
            space_was_pressed_last_frame = false; // Сбрасываем флаг, когда клавиша отпущена
        }

        // Проверка нажатия клавиши 'R' для сброса (можно добавить другую клавишу)
        if (GetAsyncKeyState('R') & 0x8000) {
            is_running = false;
            is_paused = false;
            current_time.safe(); //сохраняем время
            current_time.reset(); // Сбрасываем время
            // Выводим "00 Hour 00 Min 00 sec" после сброса
            cout << " 00 Hour 00 Min 00 sec                  \r";
            this_thread::sleep_for(chrono::milliseconds(200)); // шоб не триггерить много раз
        }

        this_thread::sleep_for(chrono::milliseconds(50)); // шоб не грузить процессор (с 6 до 25)
    }
}

// Функция таймера, которая будет работать в отдельном потоке
void timer_logic() {
    while (true) {
        if (is_running && !is_paused) {
            // Рассчитываем прошедшее время с момента запуска/возобновления
            auto now = steady_clock::now();
            auto elapsed = duration_cast<seconds>(now - start_time);
            long long total_seconds = elapsed.count();

            // Обновляем часы, минуты, секунды
            current_time.seconds = total_seconds % 60;
            current_time.minutes = (total_seconds / 60) % 60;
            current_time.hours = total_seconds / 3600;

            // Выводим время. Добавляем пробелы для перезаписи предыдущего вывода, если новое время короче.
            current_time.display();
            if (is_paused) {
                cout << " (Paused)"; // Индикация паузы
            }
            cout << "                                    \r"; // Добавляем пробелы для очистки строки
        }
        else if (is_running && is_paused) {
            // Если на паузе, просто выводим текущее время с индикатором паузы
            current_time.display();
            cout << " (Paused)                            \r";
        }

        this_thread::sleep_for(chrono::milliseconds(100)); // Обновляем вывод примерно 10 раз в секунду
    }
}

int main() {
    setlocale(LC_ALL, "Rus");

    cout << "Таймер запущен." << endl;
    cout << "Нажмите ПРОБЕЛ для старта/паузы/возобновления." << endl;
    cout << "Нажмите 'R' для сброса." << endl;
    cout << "---------------------------------------------" << endl;

    // Запускаем функцию управления в отдельном потоке, чтобы она не блокировала основной
    thread input_thread(handle_input);
    // Запускаем логику таймера в отдельном потоке
    thread timer_thread(timer_logic);

    // Основной поток будет ждать завершения потоков (которые бесконечны)
    input_thread.join();
    timer_thread.join();

    return 0;
}