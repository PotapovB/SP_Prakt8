#include <iostream>
#include <Windows.h>
#include <conio.h>
#include <iomanip>

using namespace std;

const int TURTLE_COUNT = 10;
const int TRACK_LENGTH = 50;
const int MAX_STEP = 2;
const int MIN_DELAY_MS = 1000;
const int MAX_DELAY_MS = 3000;
const int DRAW_TRACK_DELAY_MS = 100;

int turtle_positions[TURTLE_COUNT];
volatile long winner_id = -1;
volatile long finished_count = 0;

void draw_track() {
    char track[TURTLE_COUNT][TRACK_LENGTH + 1]; // +1 строкам для \0

    system("cls");

    // Заполнение трека
    for (int i = 0; i < TURTLE_COUNT; i++) {
        for (int j = 0; j < TRACK_LENGTH; j++) {
            track[i][j] = '.';
        }
        track[i][TRACK_LENGTH] = '\0';
    }

    // Размещение черепах на треке
    for (int i = 0; i < TURTLE_COUNT; i++) {
        int position = turtle_positions[i];
        if (position >= 0 && position < TRACK_LENGTH && i >= 0 && i < TURTLE_COUNT) {
            track[i][position] = 'T';
        }
    }

    // Отрисовка трека
    for (int i = 0; i < TURTLE_COUNT; i++) {
        cout << track[i] << " " << right << setw(2) << i + 1
            << " [" << right << setw(2) << turtle_positions[i] + 1 << " / " << TRACK_LENGTH << "]";
        if (winner_id == i)
        {
            cout << " <-- Победитель";
        }
        cout << endl;
    }
}

void update_turtle_position(int turtle_id) {
    int step = rand() % (MAX_STEP + 1);
    turtle_positions[turtle_id] += step;

    if (turtle_positions[turtle_id] > TRACK_LENGTH - 1) {
        turtle_positions[turtle_id] = TRACK_LENGTH - 1;
    }
}

void check_race_status(int turtle_id) {
    if (turtle_positions[turtle_id] >= TRACK_LENGTH - 1) {
        finished_count++;

        if (winner_id == -1) {
            winner_id = turtle_id;
        }
    }
}

DWORD WINAPI turtle_thread(LPVOID lpParam) {
    int turtle_id = (int)lpParam;

    srand(GetTickCount64() + turtle_id);

    while (turtle_positions[turtle_id] < TRACK_LENGTH - 1) {
        update_turtle_position(turtle_id);

        check_race_status(turtle_id);

        // Задержка только если черепашка еще не финишировала
        if (turtle_positions[turtle_id] < TRACK_LENGTH - 1) {
            int delay = rand() % (MAX_DELAY_MS - MIN_DELAY_MS + 1) + MIN_DELAY_MS;
            Sleep(delay);
        }
    }

    return 0;
}

void setup_turtles(int turtle_count) {
    for (int i = 0; i < turtle_count; i++) {
        turtle_positions[i] = 0;
    }
}

bool create_turtle_threads(HANDLE threads[], DWORD id_threads[]) {
    for (int i = 0; i < TURTLE_COUNT; i++) {
        threads[i] = CreateThread(NULL, 0, turtle_thread, (void*)i, 0, &id_threads[i]);
        if (threads[i] == NULL) {
            return false;
        }
    }
    return true;
}

void cleanup_resources(HANDLE threads[], int thread_count) {
    for (int i = 0; i < thread_count; i++) {
        if (threads[i] != NULL) {
            CloseHandle(threads[i]);
        }
    }
}

int main() {
    setlocale(LC_ALL, "RU-ru");

    setup_turtles(TURTLE_COUNT);

    draw_track();
    cout << "\nНажмите любую клавишу для старта гонки\n";
    _getch();

    winner_id = -1;
    finished_count = 0;

    HANDLE threads[TURTLE_COUNT];
    DWORD id_threads[TURTLE_COUNT];

    // Создание потоков
    if (!create_turtle_threads(threads, id_threads)) {
        cerr << "Ошибка создания потоков!\n";
        cleanup_resources(threads, TURTLE_COUNT);
        return GetLastError();
    }

    while (finished_count < TURTLE_COUNT)
    {
        draw_track();

        Sleep(DRAW_TRACK_DELAY_MS);
    }

    // Ожидание завершения всех потоков
    WaitForMultipleObjects(TURTLE_COUNT, threads, TRUE, INFINITE);

    draw_track();

    // Вывод результатов
    cout << "\nГонка завершена!\n";
    cout << "Победителем становится черепашка с номером " << winner_id + 1 << endl;

    cleanup_resources(threads, TURTLE_COUNT);

    return 0;
}