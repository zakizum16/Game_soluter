#include <iostream>
#include <conio.h>
#include <windows.h>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <sstream>

using namespace std;

const int FIELD_SIZE = 7;

class Car {
public:
    int x, y;
    bool horizontal; // true - горизонтальная, false - вертикальная
    int size; // 2 или 3

    Car(int x, int y, bool horizontal, int size) : x(x), y(y), horizontal(horizontal), size(size) {}
};

class Game {
private:
    int playerX, playerY; // playerX указывает на ПРАВУЮ клетку игрока
    vector<Car> cars;
    bool gameWon;
    bool placingCars; // true - режим расстановки машин, false - режим игры
    bool placingPlayer; // true - режим установки игрока
    bool movingCar; // true - режим перемещения машины
    int cursorX, cursorY; // позиция курсора при расстановке
    bool carHorizontal; // ориентация новой машины
    int carSize; // размер новой машины (2 или 3)
    int cars2x1Count; // счетчик машин 2x1
    int cars3x1Count; // счетчик машин 3x1
    int selectedCarIndex; // индекс выбранной машины для перемещения

    void clearScreen() {
        system("cls");
    }

    bool isCellOccupied(int x, int y, int ignoreCarIndex = -1) {
        // Проверяем, не занята ли клетка игроком
        if ((!placingCars && !placingPlayer) && playerX != -1) { // Игрок установлен
            // Игрок всегда горизонтальный 2x1, занимает (playerX-1, playerY) и (playerX, playerY)
            if (y == playerY && (x == playerX - 1 || x == playerX)) return true;
        }

        // Проверяем, не занята ли клетка машиной
        for (int i = 0; i < cars.size(); i++) {
            if (i == ignoreCarIndex) continue; // Игнорируем указанную машину

            const auto& car = cars[i];
            if (car.horizontal) {
                // Горизонтальная машина занимает несколько клеток по X
                for (int j = 0; j < car.size; j++) {
                    if (x == car.x + j && y == car.y) return true;
                }
            }
            else {
                // Вертикальная машина занимает несколько клеток по Y
                for (int j = 0; j < car.size; j++) {
                    if (x == car.x && y == car.y + j) return true;
                }
            }
        }
        return false;
    }

    bool canPlaceCar(int x, int y, bool horizontal, int size) {
        if (horizontal) {
            // Проверяем границы для горизонтальной машины
            if (x < 1 || x + size - 1 >= FIELD_SIZE || y < 1 || y >= FIELD_SIZE) return false;
            // Проверяем, не заняты ли клетки
            for (int i = 0; i < size; i++) {
                if (isCellOccupied(x + i, y)) return false;
            }
        }
        else {
            // Проверяем границы для вертикальной машины
            if (x < 1 || x >= FIELD_SIZE || y < 1 || y + size - 1 >= FIELD_SIZE) return false;
            // Проверяем, не заняты ли клетки
            for (int i = 0; i < size; i++) {
                if (isCellOccupied(x, y + i)) return false;
            }
        }
        return true;
    }

    void placeCar() {
        // Проверяем ограничения по количеству машин
        if (carSize == 2 && cars2x1Count >= 7) {
            cout << "\nДостигнут лимит машин 2x1 (7 штук)!";
            _getch();
            return;
        }
        if (carSize == 3 && cars3x1Count >= 4) {
            cout << "\nДостигнут лимит машин 3x1 (4 штуки)!";
            _getch();
            return;
        }

        if (canPlaceCar(cursorX, cursorY, carHorizontal, carSize)) {
            cars.emplace_back(cursorX, cursorY, carHorizontal, carSize);
            if (carSize == 2) cars2x1Count++;
            else cars3x1Count++;
        }
    }

    bool canMovePlayer(int dx, int dy) {
        // Игрок всегда горизонтальный 2x1, playerX - правая клетка
        if (dx != 0) { // Движение по X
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
        else { // Движение по Y
            int newY = playerY + dy;
            if (newY < 1 || newY >= FIELD_SIZE) return false;
            // Проверяем обе клетки игрока
            if (isCellOccupied(playerX - 1, newY) || isCellOccupied(playerX, newY)) return false;
        }
        return true;
    }

    void movePlayer(int dx, int dy) {
        if (canMovePlayer(dx, dy)) {
            playerX += dx;
            playerY += dy;

            // Проверка победы - правая клетка игрока у выхода
            if (playerY == 3 && playerX == FIELD_SIZE - 1) {
                gameWon = true;
            }
        }
    }

    bool canMoveCar(int carIndex, int dx, int dy) {
        if (carIndex < 0 || carIndex >= cars.size()) return false;

        Car& car = cars[carIndex];

        // Проверяем направление движения согласно ориентации машины
        if (car.horizontal && dy != 0) return false; // Горизонтальная - только по X
        if (!car.horizontal && dx != 0) return false; // Вертикальная - только по Y

        if (car.horizontal) {
            // Движение по горизонтали
            if (dx > 0) { // Вправо
                int checkX = car.x + car.size;
                if (checkX >= FIELD_SIZE) return false;
                if (isCellOccupied(checkX, car.y, carIndex)) return false;
            }
            else { // Влево
                int checkX = car.x - 1;
                if (checkX < 1) return false;
                if (isCellOccupied(checkX, car.y, carIndex)) return false;
            }
        }
        else {
            // Движение по вертикали
            if (dy > 0) { // Вниз
                int checkY = car.y + car.size;
                if (checkY >= FIELD_SIZE) return false;
                if (isCellOccupied(car.x, checkY, carIndex)) return false;
            }
            else { // Вверх
                int checkY = car.y - 1;
                if (checkY < 1) return false;
                if (isCellOccupied(car.x, checkY, carIndex)) return false;
            }
        }
        return true;
    }

    void moveCar(int carIndex, int dx, int dy) {
        if (canMoveCar(carIndex, dx, dy)) {
            cars[carIndex].x += dx;
            cars[carIndex].y += dy;
        }
    }

    void drawField() {
        if (placingCars) {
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
            cout << "Стрелки - движение игрока, M - перемещать машины, R - перерасстановка\n";
            cout << "ESC - выход, Выход справа на 3 клетке сверху\n\n";
        }

        // Создаем матрицу поля
        vector<vector<char>> field(FIELD_SIZE + 1, vector<char>(FIELD_SIZE + 1));

        // Заполняем поле
        for (int y = 0; y <= FIELD_SIZE; y++) {
            for (int x = 0; x <= FIELD_SIZE; x++) {
                if (y == 0 || x == 0 || y == FIELD_SIZE || x == FIELD_SIZE) {
                    if (y == 3 && x == FIELD_SIZE) {
                        field[x][y] = 'E'; // Выход
                    }
                    else {
                        field[x][y] = '#'; // Граница
                    }
                }
                else {
                    field[x][y] = '.'; // Пустая клетка
                }
            }
        }

        // Размещаем машины на поле
        for (int i = 0; i < cars.size(); i++) {
            const auto& car = cars[i];
            char carChar = (car.size == 2) ? ('A' + i) : ('1' + i); // Буквы для 2x1, цифры для 3x1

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

            // Подсвечиваем выбранную машину
            if (movingCar && i == selectedCarIndex) {
                if (car.horizontal) {
                    for (int j = 0; j < car.size; j++) {
                        if (car.x + j <= FIELD_SIZE && car.y <= FIELD_SIZE) {
                            field[car.x + j][car.y] = '*';
                        }
                    }
                }
                else {
                    for (int j = 0; j < car.size; j++) {
                        if (car.x <= FIELD_SIZE && car.y + j <= FIELD_SIZE) {
                            field[car.x][car.y + j] = '*';
                        }
                    }
                }
            }
        }

        // Размещаем игрока (playerX - правая клетка)
        if ((!placingCars && !placingPlayer) && playerX != -1) {
            field[playerX - 1][playerY] = 'P'; // Левая клетка игрока
            field[playerX][playerY] = 'P';     // Правая клетка игрока
        }

        // Показываем курсор в режимах расстановки
        if (placingCars || placingPlayer || movingCar) {
            if (placingCars) {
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
                // Показываем игрока в режиме установки
                if (cursorX - 1 >= 1 && cursorX < FIELD_SIZE && cursorY >= 1 && cursorY < FIELD_SIZE) {
                    field[cursorX - 1][cursorY] = 'X';
                    field[cursorX][cursorY] = 'X';
                }
            }
            else if (movingCar) {
                // Подсвечиваем клетку под курсором в режиме перемещения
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
                else if (field[x][y] == '*') {
                    cout << " \033[96m*\033[0m "; // Голубая выбранная машина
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
        if (placingCars) {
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

        // Используем stringstream вместо sprintf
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
    }

    void removeLastCar() {
        if (!cars.empty()) {
            Car lastCar = cars.back();
            if (lastCar.size == 2) cars2x1Count--;
            else cars3x1Count--;
            cars.pop_back();
        }
    }

    void moveCursor(int dx, int dy) {
        int newX = cursorX + dx;
        int newY = cursorY + dy;

        if (newX >= 1 && newX < FIELD_SIZE && newY >= 1 && newY < FIELD_SIZE) {
            if (placingCars) {
                // Проверяем, чтобы машина не выходила за границы при движении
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
                // Для игрока проверяем, чтобы левая клетка тоже была в границах
                if (newX - 1 >= 1) {
                    cursorX = newX;
                    cursorY = newY;
                }
            }
            else {
                // В режиме перемещения машин просто двигаем курсор
                cursorX = newX;
                cursorY = newY;
            }
        }
    }

public:
    Game() : playerX(-1), playerY(-1), gameWon(false),
        placingCars(true), placingPlayer(false), movingCar(false),
        cursorX(1), cursorY(1), carHorizontal(true), carSize(2),
        cars2x1Count(0), cars3x1Count(0), selectedCarIndex(-1) {
        srand(time(0));
    }

    void run() {
        cout << "Добро пожаловать в игру!\n";
        cout << "Расставьте машины, установите игрока, затем играйте!\n";
        cout << "Нажмите любую клавишу для начала...";
        _getch();

        while (true) {
            clearScreen();
            drawField();

            if (gameWon) {
                cout << "\nНажмите любую клавишу для выхода...";
                _getch();
                break;
            }

            if (_kbhit()) {
                int key = _getch();

                if (placingCars) {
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
                    }
                    else if (key == '2') { carSize = 2; }
                    else if (key == '3') { carSize = 3; }
                    else if (key == 'c' || key == 'C') { clearCars(); }
                    else if (key == 83) { removeLastCar(); }
                    else if (key == 'p' || key == 'P') {
                        if (cars.size() > 0) {
                            placingCars = false;
                            placingPlayer = true;
                            cursorX = 2; // Стартовая позиция для игрока
                            cursorY = 3;
                        }
                        else {
                            cout << "\nСначала установите хотя бы одну машину!";
                            _getch();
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
                    else if (key == 13) { // ENTER - установить игрока
                        // Проверяем, можно ли установить игрока
                        if (!isCellOccupied(cursorX - 1, cursorY) && !isCellOccupied(cursorX, cursorY)) {
                            playerX = cursorX;
                            playerY = cursorY;
                            placingPlayer = false;
                        }
                        else {
                            cout << "\nНевозможно установить игрока здесь!";
                            _getch();
                        }
                    }
                }
                else if (movingCar) {
                    // Режим перемещения машин
                    if (key == 0 || key == 224) {
                        key = _getch();
                        if (selectedCarIndex >= 0) {
                            // Перемещаем выбранную машину
                            switch (key) {
                            case 72: moveCar(selectedCarIndex, 0, -1); break; // Вверх
                            case 80: moveCar(selectedCarIndex, 0, 1); break;  // Вниз
                            case 75: moveCar(selectedCarIndex, -1, 0); break; // Влево
                            case 77: moveCar(selectedCarIndex, 1, 0); break;  // Вправо
                            }
                        }
                        else {
                            // Двигаем курсор для выбора машины
                            switch (key) {
                            case 72: moveCursor(0, -1); break;
                            case 80: moveCursor(0, 1); break;
                            case 75: moveCursor(-1, 0); break;
                            case 77: moveCursor(1, 0); break;
                            }
                        }
                    }
                    else if (key == 13) { // ENTER - выбрать/отменить машину
                        if (selectedCarIndex >= 0) {
                            selectedCarIndex = -1; // Отменить выбор
                        }
                        else {
                            selectedCarIndex = getCarAtCursor(); // Выбрать машину под курсором
                        }
                    }
                    else if (key == 'm' || key == 'M') {
                        movingCar = false;
                        selectedCarIndex = -1;
                    }
                }
                else {
                    // Режим игры
                    if (key == 0 || key == 224) {
                        key = _getch();
                        switch (key) {
                        case 72: movePlayer(0, -1); break;
                        case 80: movePlayer(0, 1); break;
                        case 75: movePlayer(-1, 0); break;
                        case 77: movePlayer(1, 0); break;
                        }
                    }
                    else if (key == 27) { break; } // ESC
                    else if (key == 'w' || key == 'W') { movePlayer(0, -1); }
                    else if (key == 's' || key == 'S') { movePlayer(0, 1); }
                    else if (key == 'a' || key == 'A') { movePlayer(-1, 0); }
                    else if (key == 'd' || key == 'D') { movePlayer(1, 0); }
                    else if (key == 'm' || key == 'M') { movingCar = true; } // Режим перемещения машин
                    else if (key == 'r' || key == 'R') { // Перейти к расстановке
                        placingCars = true;
                        placingPlayer = false;
                        movingCar = false;
                    }
                }
            }

            Sleep(50);
        }

        cout << "\nИгра завершена!" << endl;
    }
};

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    Game game;
    game.run();

    return 0;
}