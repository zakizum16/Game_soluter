#include <iostream>
#include <conio.h>
#include <windows.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <map>
#include <queue>
#include <set>
#include <algorithm>
#include <fstream>
#include <iomanip>

using namespace std;

const int FIELD_SIZE = 7;

class Car {
public:
    int x, y;
    bool horizontal;
    int size;

    Car(int x, int y, bool horizontal, int size) : x(x), y(y), horizontal(horizontal), size(size) {}

    bool operator==(const Car& other) const {
        return x == other.x && y == other.y && horizontal == other.horizontal && size == other.size;
    }
};

class GameState {
public:
    vector<Car> cars;
    int playerX, playerY;

    // Конструктор по умолчанию
    GameState() : playerX(-1), playerY(-1) {}

    // Конструктор с параметрами
    GameState(const vector<Car>& cars, int playerX, int playerY) : cars(cars), playerX(playerX), playerY(playerY) {}

    // Оператор сравнения для использования в map/set
    bool operator<(const GameState& other) const {
        if (playerX != other.playerX) return playerX < other.playerX;
        if (playerY != other.playerY) return playerY < other.playerY;
        if (cars.size() != other.cars.size()) return cars.size() < other.cars.size();

        for (size_t i = 0; i < cars.size(); i++) {
            if (cars[i].x != other.cars[i].x) return cars[i].x < other.cars[i].x;
            if (cars[i].y != other.cars[i].y) return cars[i].y < other.cars[i].y;
            if (cars[i].horizontal != other.cars[i].horizontal) return cars[i].horizontal < other.cars[i].horizontal;
            if (cars[i].size != other.cars[i].size) return cars[i].size < other.cars[i].size;
        }
        return false;
    }

    bool operator==(const GameState& other) const {
        if (playerX != other.playerX || playerY != other.playerY) return false;
        if (cars.size() != other.cars.size()) return false;

        for (size_t i = 0; i < cars.size(); i++) {
            if (!(cars[i] == other.cars[i])) return false;
        }
        return true;
    }
};

class Game {
private:
    int playerX, playerY;
    vector<Car> cars;
    bool gameWon;
    bool placingCars;
    bool placingPlayer;
    bool movingCar;
    int cursorX, cursorY;
    bool carHorizontal;
    int carSize;
    int cars2x1Count;
    int cars3x1Count;
    int selectedCarIndex;
    bool solving;
    vector<GameState> solution;
    int solutionStep;

    // Логирование
    ofstream logStream;
    string logPath = "D:/game_log.txt";

    void openLog() {
        logStream.open(logPath, ios::app | ios::out);
        if (logStream.is_open()) {
            log("=== Запуск нового сеанса игры ===");
        }
        else {
            cerr << "Не удалось открыть лог-файл: " << logPath << endl;
        }
    }

    string currentTimestamp() {
        time_t t = time(nullptr);
        struct tm tm;
        localtime_s(&tm, &t);
        stringstream ss;
        ss << put_time(&tm, "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    void log(const string& msg) {
        string line = currentTimestamp() + " | " + msg;
        if (logStream.is_open()) {
            logStream << line << endl;
            logStream.flush();
        }
        else {
            // если лог не открылся, выводим в cerr
            cerr << "LOG FAIL: " << line << endl;
        }
    }

    void closeLog() {
        if (logStream.is_open()) {
            log("=== Завершение сеанса игры ===");
            logStream.close();
        }
    }

    void clearScreen() {
        system("cls");
    }

    bool isCellOccupied(int x, int y, int ignoreCarIndex = -1) {
        if ((!placingCars && !placingPlayer) && playerX != -1) {
            if (y == playerY && (x == playerX - 1 || x == playerX)) return true;
        }

        for (int i = 0; i < cars.size(); i++) {
            if (i == ignoreCarIndex) continue;

            const auto& car = cars[i];
            if (car.horizontal) {
                for (int j = 0; j < car.size; j++) {
                    if (x == car.x + j && y == car.y) return true;
                }
            }
            else {
                for (int j = 0; j < car.size; j++) {
                    if (x == car.x && y == car.y + j) return true;
                }
            }
        }
        return false;
    }

    bool canPlaceCar(int x, int y, bool horizontal, int size) {
        if (horizontal) {
            if (x < 1 || x + size - 1 >= FIELD_SIZE || y < 1 || y >= FIELD_SIZE) return false;
            for (int i = 0; i < size; i++) {
                if (isCellOccupied(x + i, y)) return false;
            }
        }
        else {
            if (x < 1 || x >= FIELD_SIZE || y < 1 || y + size - 1 >= FIELD_SIZE) return false;
            for (int i = 0; i < size; i++) {
                if (isCellOccupied(x, y + i)) return false;
            }
        }
        return true;
    }

    void placeCar() {
        if (carSize == 2 && cars2x1Count >= 7) {
            cout << "\nДостигнут лимит машин 2x1 (7 штук)!";
            _getch();
            log("Попытка поставить машину 2x1 — достигнут лимит (7).");
            return;
        }
        if (carSize == 3 && cars3x1Count >= 4) {
            cout << "\nДостигнут лимит машин 3x1 (4 штуки)!";
            _getch();
            log("Попытка поставить машину 3x1 — достигнут лимит (4).");
            return;
        }

        if (canPlaceCar(cursorX, cursorY, carHorizontal, carSize)) {
            cars.emplace_back(cursorX, cursorY, carHorizontal, carSize);
            if (carSize == 2) cars2x1Count++;
            else cars3x1Count++;

            stringstream ss;
            ss << "Поставлена машина: size=" << carSize << " orient=" << (carHorizontal ? "H" : "V")
                << " pos=(" << cursorX << "," << cursorY << ") total=" << cars.size();
            log(ss.str());
        }
        else {
            stringstream ss;
            ss << "Невозможно поставить машину: size=" << carSize << " orient=" << (carHorizontal ? "H" : "V")
                << " pos=(" << cursorX << "," << cursorY << ")";
            log(ss.str());
        }
    }

    bool canMovePlayer(int dx, int dy) {
        // Игрок может двигаться ТОЛЬКО по горизонтали (влево/вправо)
        if (dy != 0) {
            return false; // Запрещаем движение по вертикали
        }

        if (dx != 0) {
            if (dx > 0) { // Движение вправо
                int checkX = playerX + 1;
                if (checkX >= FIELD_SIZE) return false;
                if (isCellOccupied(checkX, playerY)) return false;
            }
            else { // Движение влево
                int checkX = playerX - 2;
                if (checkX < 1) return false;
                if (isCellOccupied(checkX, playerY)) return false;
            }
        }
        return true;
    }

    void movePlayer(int dx, int dy) {
        // Игрок может двигаться ТОЛЬКО по горизонтали
        if (dy != 0) {
            return; // Игнорируем вертикальное движение
        }

        if (canMovePlayer(dx, dy)) {
            int oldX = playerX, oldY = playerY;
            playerX += dx;
            playerY += dy;

            stringstream ss;
            ss << "Игрок переместился: from=(" << oldX << "," << oldY << ") to=(" << playerX << "," << playerY << ")";
            log(ss.str());

            // Проверка победы - правая клетка игрока у выхода
            if (playerY == 3 && playerX == FIELD_SIZE - 1) {
                gameWon = true;
                log("Игрок достиг выхода — победа!");
            }
        }
        else {
            stringstream ss;
            ss << "Невозможно переместить игрока по dx=" << dx << " dy=" << dy << " — блокировка.";
            log(ss.str());
        }
    }

    bool canMoveCar(int carIndex, int dx, int dy) {
        if (carIndex < 0 || carIndex >= cars.size()) return false;

        Car& car = cars[carIndex];

        if (car.horizontal && dy != 0) return false;
        if (!car.horizontal && dx != 0) return false;

        if (car.horizontal) {
            if (dx > 0) {
                int checkX = car.x + car.size;
                if (checkX >= FIELD_SIZE) return false;
                if (isCellOccupied(checkX, car.y, carIndex)) return false;
            }
            else {
                int checkX = car.x - 1;
                if (checkX < 1) return false;
                if (isCellOccupied(checkX, car.y, carIndex)) return false;
            }
        }
        else {
            if (dy > 0) {
                int checkY = car.y + car.size;
                if (checkY >= FIELD_SIZE) return false;
                if (isCellOccupied(car.x, checkY, carIndex)) return false;
            }
            else {
                int checkY = car.y - 1;
                if (checkY < 1) return false;
                if (isCellOccupied(car.x, checkY, carIndex)) return false;
            }
        }
        return true;
    }

    void moveCar(int carIndex, int dx, int dy) {
        if (canMoveCar(carIndex, dx, dy)) {
            int oldX = cars[carIndex].x;
            int oldY = cars[carIndex].y;
            cars[carIndex].x += dx;
            cars[carIndex].y += dy;

            stringstream ss;
            ss << "Машина " << carIndexToChar(carIndex) << " перемещена: from=(" << oldX << "," << oldY << ") to=("
                << cars[carIndex].x << "," << cars[carIndex].y << ")";
            log(ss.str());
        }
        else {
            stringstream ss;
            ss << "Невозможно переместить машину " << carIndexToChar(carIndex) << " dx=" << dx << " dy=" << dy << " — блокировка.";
            log(ss.str());
        }
    }

    // Методы для решения головоломки
    bool isWon(const GameState& state) {
        return state.playerY == 3 && state.playerX == FIELD_SIZE - 1;
    }

    bool isCellOccupiedInState(const GameState& state, int x, int y, int ignoreCarIndex = -1) {
        if (y == state.playerY && (x == state.playerX - 1 || x == state.playerX)) return true;

        for (int i = 0; i < state.cars.size(); i++) {
            if (i == ignoreCarIndex) continue;

            const Car& car = state.cars[i];
            if (car.horizontal) {
                for (int j = 0; j < car.size; j++) {
                    if (x == car.x + j && y == car.y) return true;
                }
            }
            else {
                for (int j = 0; j < car.size; j++) {
                    if (x == car.x && y == car.y + j) return true;
                }
            }
        }
        return false;
    }

    bool canMoveCarInState(const GameState& state, int carIndex, int dx, int dy) {
        if (carIndex < 0 || carIndex >= state.cars.size()) return false;

        const Car& car = state.cars[carIndex];

        if (car.horizontal && dy != 0) return false;
        if (!car.horizontal && dx != 0) return false;

        if (car.horizontal) {
            if (dx > 0) {
                int checkX = car.x + car.size;
                if (checkX >= FIELD_SIZE) return false;
                if (isCellOccupiedInState(state, checkX, car.y, carIndex)) return false;
            }
            else {
                int checkX = car.x - 1;
                if (checkX < 1) return false;
                if (isCellOccupiedInState(state, checkX, car.y, carIndex)) return false;
            }
        }
        else {
            if (dy > 0) {
                int checkY = car.y + car.size;
                if (checkY >= FIELD_SIZE) return false;
                if (isCellOccupiedInState(state, car.x, checkY, carIndex)) return false;
            }
            else {
                int checkY = car.y - 1;
                if (checkY < 1) return false;
                if (isCellOccupiedInState(state, car.x, checkY, carIndex)) return false;
            }
        }
        return true;
    }

    bool canMovePlayerInState(const GameState& state, int dx, int dy) {
        // Игрок может двигаться ТОЛЬКО по горизонтали
        if (dy != 0) {
            return false; // Запрещаем движение по вертикали
        }

        if (dx != 0) {
            if (dx > 0) {
                int checkX = state.playerX + 1;
                if (checkX >= FIELD_SIZE) return false;
                if (isCellOccupiedInState(state, checkX, state.playerY)) return false;
            }
            else {
                int checkX = state.playerX - 2;
                if (checkX < 1) return false;
                if (isCellOccupiedInState(state, checkX, state.playerY)) return false;
            }
        }
        return true;
    }

    vector<GameState> getNeighbors(const GameState& state) {
        vector<GameState> neighbors;

        // Ходы игрока
        int playerDx[] = { 0, 0, -1, 1 };
        int playerDy[] = { -1, 1, 0, 0 };

        for (int i = 0; i < 4; i++) {
            if (canMovePlayerInState(state, playerDx[i], playerDy[i])) {
                GameState newState = state;
                newState.playerX += playerDx[i];
                newState.playerY += playerDy[i];
                neighbors.push_back(newState);
            }
        }

        // Ходы машин
        int carDx[] = { 0, 0, -1, 1 };
        int carDy[] = { -1, 1, 0, 0 };

        for (int carIndex = 0; carIndex < state.cars.size(); carIndex++) {
            for (int i = 0; i < 4; i++) {
                if (canMoveCarInState(state, carIndex, carDx[i], carDy[i])) {
                    GameState newState = state;
                    newState.cars[carIndex].x += carDx[i];
                    newState.cars[carIndex].y += carDy[i];
                    neighbors.push_back(newState);
                }
            }
        }

        return neighbors;
    }

    vector<GameState> solvePuzzle() {
        GameState startState(cars, playerX, playerY);
        map<GameState, GameState> cameFrom;
        queue<GameState> q;
        set<GameState> visited;

        q.push(startState);
        visited.insert(startState);
        cameFrom[startState] = startState;

        log("Запущен поиск решения (BFS).");

        size_t nodesVisited = 0;

        while (!q.empty()) {
            GameState current = q.front();
            q.pop();

            nodesVisited++;

            if (isWon(current)) {
                // Восстанавливаем путь
                vector<GameState> path;
                GameState state = current;

                while (!(state == cameFrom[state])) {
                    path.push_back(state);
                    state = cameFrom[state];
                }
                path.push_back(startState);
                reverse(path.begin(), path.end());

                stringstream ss;
                ss << "Решение найдено. Длина пути: " << path.size() << ". Посещено узлов: " << nodesVisited;
                log(ss.str());

                return path;
            }

            vector<GameState> neighbors = getNeighbors(current);
            for (const GameState& neighbor : neighbors) {
                if (visited.find(neighbor) == visited.end()) {
                    visited.insert(neighbor);
                    cameFrom[neighbor] = current;
                    q.push(neighbor);
                }
            }
        }

        stringstream ss;
        ss << "Решение не найдено. Посещено узлов: " << nodesVisited;
        log(ss.str());

        return vector<GameState>(); // Решение не найдено
    }

    void applySolutionStep(int step) {
        if (step < solution.size()) {
            const GameState& state = solution[step];
            cars = state.cars;
            playerX = state.playerX;
            playerY = state.playerY;
            solutionStep = step;

            stringstream ss;
            ss << "Применён шаг решения: " << step << " posPlayer=(" << playerX << "," << playerY << ")";
            log(ss.str());

            if (isWon(state)) {
                gameWon = true;
                log("Шаг решения завершён: игрок на выходе — победа.");
            }
        }
    }

    void drawField() {
        if (solving) {
            cout << "=== РЕЖИМ АВТОМАТИЧЕСКОГО РЕШЕНИЯ ===\n";
            cout << "Стрелки - следующий/предыдущий ход, A - авто-проигрывание\n";
            cout << "M - выход из режима решения\n";
            cout << "Ход: " << solutionStep << "/" << (solution.size() - 1) << "\n\n";
        }
        else if (placingCars) {
            cout << "=== РЕЖИМ РАССТАНОВКИ МАШИН ===\n";
            cout << "Стрелки - движение, SPACE - поворот, 2/3 - размер, ENTER - поставить\n";
            cout << "P - установить игрока, C - очистить, Del - удалить последнюю\n";
            cout << "Лимиты: 7 машин 2x1, 4 машины 3x1\n\n";
        }
        else if (placingPlayer) {
            cout << "=== РЕЖИМ УСТАНОВКИ ИГРОКА ===\n";
            cout << "Стрелки - движение, ENTER - установить игрока\n";
            cout << "Игрок всегда горизонтальный 2x1 (курсор - правая клетка)\n\n";
        }
        else if (movingCar) {
            cout << "=== РЕЖИМ ПЕРЕМЕЩЕНИЯ МАШИН ===\n";
            cout << "Стрелки - выбрать машину, ENTER - выбрать/перемещать, M - выйти из режима\n";
            cout << "Выбрана машина: " << (selectedCarIndex >= 0 ? getCarInfo(selectedCarIndex) : "нет") << "\n\n";
        }
        else {
            cout << "=== РЕЖИМ ИГРЫ ===\n";
            cout << "СТРЕЛКИ - движение игрока, M - перемещать машины, R - перерасстановка\n";
            cout << "S - автоматическое решение, ESC - выход\n";
            cout << "Выход справа на 3 клетке сверху\n\n";
        }

        vector<vector<char>> field(FIELD_SIZE + 1, vector<char>(FIELD_SIZE + 1));

        // Заполняем поле
        for (int y = 0; y <= FIELD_SIZE; y++) {
            for (int x = 0; x <= FIELD_SIZE; x++) {
                if (y == 0 || x == 0 || y == FIELD_SIZE || x == FIELD_SIZE) {
                    if (y == 3 && x == FIELD_SIZE) {
                        field[x][y] = 'E';
                    }
                    else {
                        field[x][y] = '#';
                    }
                }
                else {
                    field[x][y] = '.';
                }
            }
        }

        // Размещаем машины на поле
        for (int i = 0; i < cars.size(); i++) {
            const auto& car = cars[i];
            char carChar = (car.size == 2) ? ('A' + i) : ('1' + i);

            if (car.horizontal) {
                for (int j = 0; j < car.size; j++) {
                    field[car.x + j][car.y] = carChar;
                }
            }
            else {
                for (int j = 0; j < car.size; j++) {
                    field[car.x][car.y + j] = carChar;
                }
            }
        }

        // РАЗМЕЩАЕМ ИГРОКА - ИСПРАВЛЕНО: отображаем во всех режимах кроме расстановки
        if (playerX != -1) {
            if (!placingCars && !placingPlayer) {
                // Отображаем игрока в режиме игры и режиме решения
                field[playerX - 1][playerY] = 'P';
                field[playerX][playerY] = 'P';
            }
        }

        // Показываем курсор в режимах расстановки
        if (placingCars || placingPlayer || movingCar) {
            if (placingCars) {
                // Курсор для расстановки машин
                if (carHorizontal) {
                    for (int i = 0; i < carSize; i++) {
                        if (cursorX + i <= FIELD_SIZE && cursorY <= FIELD_SIZE) {
                            field[cursorX + i][cursorY] = 'X';
                        }
                    }
                }
                else {
                    for (int i = 0; i < carSize; i++) {
                        if (cursorX <= FIELD_SIZE && cursorY + i <= FIELD_SIZE) {
                            field[cursorX][cursorY + i] = 'X';
                        }
                    }
                }
            }
            else if (placingPlayer) {
                // Курсор для установки игрока (показываем обе клетки игрока)
                if (cursorX - 1 >= 1 && cursorX < FIELD_SIZE && cursorY >= 1 && cursorY < FIELD_SIZE) {
                    field[cursorX - 1][cursorY] = 'X';
                    field[cursorX][cursorY] = 'X';
                }
            }
            else if (movingCar) {
                // Курсор для выбора машины (просто одна клетка)
                if (cursorX >= 1 && cursorX < FIELD_SIZE && cursorY >= 1 && cursorY < FIELD_SIZE) {
                    field[cursorX][cursorY] = 'X';
                }
            }
        }

        // Отрисовываем поле
        for (int y = 0; y <= FIELD_SIZE; y++) {
            for (int x = 0; x <= FIELD_SIZE; x++) {
                if (field[x][y] == 'P') {
                    cout << " \033[92mP\033[0m "; // Зеленый игрок
                }
                else if (field[x][y] == 'E') {
                    cout << " \033[91mE\033[0m "; // Красный выход
                }
                else if (field[x][y] == 'X') {
                    cout << " \033[93mX\033[0m "; // Желтый курсор
                }
                else if (field[x][y] >= 'A' && field[x][y] <= 'Z') {
                    cout << " \033[94m" << field[x][y] << "\033[0m "; // Синие машины 2x1
                }
                else if (field[x][y] >= '1' && field[x][y] <= '9') {
                    cout << " \033[95m" << field[x][y] << "\033[0m "; // Фиолетовые машины 3x1
                }
                else if (field[x][y] == '#') {
                    cout << " # "; // Границы
                }
                else {
                    cout << " . "; // Пустые клетки
                }
            }
            cout << endl;
        }

        // Информация о состоянии
        if (solving) {
            cout << "\nРежим решения: Ход " << solutionStep << " из " << (solution.size() - 1) << endl;
            if (solutionStep == solution.size() - 1 && gameWon) {
                cout << "\033[92mРЕШЕНИЕ НАЙДЕНО!\033[0m" << endl;
            }
        }
        else if (placingCars) {
            cout << "\nКурсор: (" << cursorX << ", " << cursorY << ")" << endl;
            cout << "Размер: " << carSize << "x1, Ориентация: " << (carHorizontal ? "горизонтальная" : "вертикальная") << endl;
            cout << "Машин 2x1: " << cars2x1Count << "/7, Машин 3x1: " << cars3x1Count << "/4" << endl;
            cout << "Всего машин: " << cars.size() << endl;
        }
        else if (placingPlayer) {
            cout << "\nКурсор (правая клетка): (" << cursorX << ", " << cursorY << ")" << endl;
            cout << "Игрок займет: (" << cursorX - 1 << "," << cursorY << ") и (" << cursorX << "," << cursorY << ")" << endl;
        }
        else if (movingCar) {
            cout << "\nКурсор: (" << cursorX << ", " << cursorY << ")" << endl;
            if (selectedCarIndex >= 0) {
                cout << "Используйте стрелки для перемещения выбранной машины" << endl;
            }
            else {
                cout << "Выберите машину для перемещения (ENTER)" << endl;
            }
        }
        else {
            if (playerX != -1) {
                cout << "\nПозиция игрока (правая клетка): (" << playerX << ", " << playerY << ")" << endl;
            }
            cout << "Машин на поле: " << cars.size() << " (2x1: " << cars2x1Count << ", 3x1: " << cars3x1Count << ")" << endl;

            if (gameWon) {
                cout << "\n\033[92mПОЗДРАВЛЯЕМ! ВЫ ВЫИГРАЛИ!\033[0m" << endl;
            }
        }
    }

    string getCarInfo(int index) {
        if (index < 0 || index >= cars.size()) return "нет";
        const auto& car = cars[index];
        string sizeStr = (car.size == 2) ? "2x1" : "3x1";
        string orientStr = car.horizontal ? "горизонтальная" : "вертикальная";

        stringstream ss;
        ss << "[" << (char)(car.size == 2 ? 'A' + index : '1' + index) << "] "
            << sizeStr << " " << orientStr << " (" << car.x << "," << car.y << ")";

        return ss.str();
    }

    int getCarAtCursor() {
        for (int i = 0; i < cars.size(); i++) {
            const auto& car = cars[i];
            if (car.horizontal) {
                for (int j = 0; j < car.size; j++) {
                    if (cursorX == car.x + j && cursorY == car.y) return i;
                }
            }
            else {
                for (int j = 0; j < car.size; j++) {
                    if (cursorX == car.x && cursorY == car.y + j) return i;
                }
            }
        }
        return -1;
    }

    void clearCars() {
        cars.clear();
        cars2x1Count = 0;
        cars3x1Count = 0;
        log("Поле очищено: удалены все машины.");
    }

    void removeLastCar() {
        if (!cars.empty()) {
            Car lastCar = cars.back();
            if (lastCar.size == 2) cars2x1Count--;
            else cars3x1Count--;
            stringstream ss;
            ss << "Удалена последняя машина: size=" << lastCar.size << " pos=(" << lastCar.x << "," << lastCar.y << ")";
            cars.pop_back();
            log(ss.str());
        }
        else {
            log("Попытка удалить последнюю машину, но список машин пуст.");
        }
    }

    void moveCursor(int dx, int dy) {
        int newX = cursorX + dx;
        int newY = cursorY + dy;

        if (newX >= 1 && newX < FIELD_SIZE && newY >= 1 && newY < FIELD_SIZE) {
            if (placingCars) {
                if (carHorizontal) {
                    if (newX + carSize - 1 < FIELD_SIZE) {
                        cursorX = newX;
                        cursorY = newY;
                    }
                }
                else {
                    if (newY + carSize - 1 < FIELD_SIZE) {
                        cursorX = newX;
                        cursorY = newY;
                    }
                }
            }
            else if (placingPlayer) {
                if (newX - 1 >= 1) {
                    cursorX = newX;
                    cursorY = newY;
                }
            }
            else {
                cursorX = newX;
                cursorY = newY;
            }

            stringstream ss;
            ss << "Курсор перемещён: (" << cursorX << "," << cursorY << ")";
            log(ss.str());
        }
        else {
            // не перемещаем курсор за пределы
            log("Попытка переместить курсор за пределы поля.");
        }
    }

    char carIndexToChar(int index) {
        if (index < 0 || index >= cars.size()) return '?';
        const auto& car = cars[index];
        return (car.size == 2) ? (char)('A' + index) : (char)('1' + index);
    }

public:
    Game() : playerX(-1), playerY(-1), gameWon(false),
        placingCars(true), placingPlayer(false), movingCar(false),
        cursorX(1), cursorY(1), carHorizontal(true), carSize(2),
        cars2x1Count(0), cars3x1Count(0), selectedCarIndex(-1),
        solving(false), solutionStep(0) {
        srand((unsigned)time(0));
        openLog();
        log("Создан объект Game.");
    }

    ~Game() {
        closeLog();
    }

    void run() {
        log("Запуск метода run().");
        cout << "Добро пожаловать в игру Первоклассный шофер ()!\n";
        cout << "Расставьте машины, установите игрока, затем играйте!\n";

        cout << "Нажмите любую клавишу для начала...";
        _getch();

        while (true) {
            clearScreen();
            drawField();

            if (gameWon && !solving) {
                cout << "\nНажмите любую клавишу для выхода...";
                _getch();
                log("Игрок выиграл и покинул игру (нажата клавиша).");
                break;
            }

            if (_kbhit()) {
                int key = _getch();

                if (solving) {
                    if (key == 's' || key == 'S') {
                        if (solutionStep < solution.size() - 1) {
                            applySolutionStep(solutionStep + 1);
                        }
                    }
                    else if (key == 'p' || key == 'P') {
                        if (solutionStep > 0) {
                            applySolutionStep(solutionStep - 1);
                        }
                    }
                    else if (key == 'a' || key == 'A') {
                        log("Запущено авто-проигрывание решения (A).");
                        for (int i = solutionStep + 1; i < solution.size(); i++) {
                            applySolutionStep(i);
                            clearScreen();
                            drawField();
                            Sleep(500);
                        }
                    }
                    else if (key == 'm' || key == 'M') {
                        solving = false;
                        log("Выход из режима решения (M).");
                    }
                }
                else if (placingCars) {
                    // Режим расстановки машин
                    if (key == 0 || key == 224) {
                        key = _getch();
                        switch (key) {
                        case 72: moveCursor(0, -1); break;
                        case 80: moveCursor(0, 1); break;
                        case 75: moveCursor(-1, 0); break;
                        case 77: moveCursor(1, 0); break;
                        }
                    }
                    else if (key == 13) { placeCar(); }
                    else if (key == ' ') {
                        carHorizontal = !carHorizontal;
                        if (carHorizontal) {
                            if (cursorX + carSize - 1 >= FIELD_SIZE) cursorX = FIELD_SIZE - carSize;
                        }
                        else {
                            if (cursorY + carSize - 1 >= FIELD_SIZE) cursorY = FIELD_SIZE - carSize;
                        }
                        stringstream ss;
                        ss << "Поворот ориентации курсора: теперь " << (carHorizontal ? "горизонтальная" : "вертикальная");
                        log(ss.str());
                    }
                    else if (key == '2') { carSize = 2; log("Выбран размер машины 2x1."); }
                    else if (key == '3') { carSize = 3; log("Выбран размер машины 3x1."); }
                    else if (key == 'c' || key == 'C') { clearCars(); }
                    else if (key == 83) { removeLastCar(); }
                    else if (key == 'p' || key == 'P') {
                        if (cars.size() > 0) {
                            placingCars = false;
                            placingPlayer = true;
                            cursorX = 2;
                            cursorY = 3;
                            log("Переключение в режим установки игрока (P).");
                        }
                        else {
                            cout << "\nСначала установите хотя бы одну машину!";
                            _getch();
                            log("Попытка перейти к установке игрока, но машин нет.");
                        }
                    }
                }
                else if (placingPlayer) {
                    // Режим установки игрока
                    if (key == 0 || key == 224) {
                        key = _getch();
                        switch (key) {
                        case 72: moveCursor(0, -1); break;
                        case 80: moveCursor(0, 1); break;
                        case 75: moveCursor(-1, 0); break;
                        case 77: moveCursor(1, 0); break;
                        }
                    }
                    else if (key == 13) {
                        if (!isCellOccupied(cursorX - 1, cursorY) && !isCellOccupied(cursorX, cursorY)) {
                            playerX = cursorX;
                            playerY = cursorY;
                            placingPlayer = false;
                            log("Игрок установлен: правая клетка=(" + to_string(playerX) + "," + to_string(playerY) + ")");
                        }
                        else {
                            cout << "\nНевозможно установить игрока здесь!";
                            _getch();
                            log("Попытка установить игрока в занятую клетку.");
                        }
                    }
                }
                else if (movingCar) {
                    // Режим перемещения машин
                    if (key == 0 || key == 224) {
                        key = _getch();
                        if (selectedCarIndex >= 0) {
                            switch (key) {
                            case 72: moveCar(selectedCarIndex, 0, -1); break;
                            case 80: moveCar(selectedCarIndex, 0, 1); break;
                            case 75: moveCar(selectedCarIndex, -1, 0); break;
                            case 77: moveCar(selectedCarIndex, 1, 0); break;
                            }
                        }
                        else {
                            switch (key) {
                            case 72: moveCursor(0, -1); break;
                            case 80: moveCursor(0, 1); break;
                            case 75: moveCursor(-1, 0); break;
                            case 77: moveCursor(1, 0); break;
                            }
                        }
                    }
                    else if (key == 13) {
                        if (selectedCarIndex >= 0) {
                            stringstream ss;
                            ss << "Снят выделенный автомобиль " << carIndexToChar(selectedCarIndex);
                            log(ss.str());
                            selectedCarIndex = -1;
                        }
                        else {
                            selectedCarIndex = getCarAtCursor();
                            stringstream ss;
                            ss << "Выделен автомобиль: " << (selectedCarIndex >= 0 ? string(1, carIndexToChar(selectedCarIndex)) : string("нет"));
                            log(ss.str());
                        }
                    }
                    else if (key == 'm' || key == 'M') {
                        movingCar = false;
                        selectedCarIndex = -1;
                        log("Выход из режима перемещения машин (M).");
                    }
                }
                else {
                    // Режим игры - ТОЛЬКО СТРЕЛКИ для движения
                    if (key == 0 || key == 224) {
                        key = _getch();
                        switch (key) {
                        case 72: movePlayer(0, -1); break;  // Стрелка вверх
                        case 80: movePlayer(0, 1); break;   // Стрелка вниз
                        case 75: movePlayer(-1, 0); break;  // Стрелка влево
                        case 77: movePlayer(1, 0); break;   // Стрелка вправо
                        }
                    }
                    else if (key == 27) { log("Пользователь нажал ESC — выход."); break; } // ESC
                    else if (key == 'm' || key == 'M') { movingCar = true; log("Переключение в режим перемещения машин (M)."); }
                    else if (key == 'r' || key == 'R') {
                        placingCars = true;
                        placingPlayer = false;
                        movingCar = false;
                        log("Переключение в режим расстановки машин (R).");
                    }
                    else if (key == 's' || key == 'S') {
                        cout << "\nПоиск решения...";
                        log("Пользователь запросил поиск решения (S).");
                        solution = solvePuzzle();
                        if (!solution.empty()) {
                            solving = true;
                            solutionStep = 0;
                            stringstream ss;
                            ss << "Решение найдено: " << solution.size() << " ходов.";
                            cout << " Решение найдено! " << solution.size() << " ходов.";
                            log(ss.str());
                        }
                        else {
                            cout << " Решение не найдено!";
                            log("Автоматический поиск решения завершился без результата.");
                        }
                        _getch();
                    }
                }
            }

            Sleep(10);
        }

        cout << "\nИгра завершена!" << endl;
        log("Игра завершена 정상.");
    }
};

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    Game game;
    game.run();

    return 0;
}
