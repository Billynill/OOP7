#ifndef GAME_WORLD_H
#define GAME_WORLD_H

#include "NPC.h"
#include <vector>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <queue>
#include <functional>
#include <sstream>

// Структура для задачи боя
struct FightTask {
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
    bool canAttackerKill;
    bool canDefenderKill;
};

// Простой наблюдатель
class Observer {
public:
    virtual ~Observer() = default;
    virtual void update(const std::string& message) = 0;
};

class ConsoleObserver : public Observer {
public:
    void update(const std::string& message) override {
        std::lock_guard<std::mutex> lock(coutMutex);
        std::cout << message << std::endl;
    }

private:
    static inline std::mutex coutMutex;
};

// Основной класс игрового мира с тремя потоками
class GameWorld {
public:
    GameWorld(int width = 100, int height = 100)
        : mapWidth(width), mapHeight(height) {
        observer = std::make_unique<ConsoleObserver>();
    }

    ~GameWorld() {
        stopGame();
    }

    void initialize(int npcCount = 50) {
        auto& gen = NPC::getGen();
        std::uniform_int_distribution<> typeDist(0, 2);
        std::uniform_int_distribution<> xDist(0, mapWidth - 1);
        std::uniform_int_distribution<> yDist(0, mapHeight - 1);

        std::lock_guard<std::shared_mutex> lock(npcsMutex);

        npcs.clear();
        for (int i = 0; i < npcCount; ++i) {
            NPC::Type type = static_cast<NPC::Type>(typeDist(gen));
            std::string typeStr;
            switch (type) {
                case NPC::Type::Bandit: typeStr = "B"; break;
                case NPC::Type::Orc: typeStr = "O"; break;
                case NPC::Type::Werewolf: typeStr = "W"; break;
            }

            std::string name = typeStr + std::to_string(i);
            int x = xDist(gen);
            int y = yDist(gen);

            auto npc = NPCFactory::createNPC(type, name, x, y);
            npcs.push_back(std::move(npc));
        }

        aliveCount = npcs.size();

        std::cout << "Инициализировано " << npcs.size() << " NPC" << std::endl;
        std::cout << "Размер карты: " << mapWidth << "x" << mapHeight << std::endl;
    }

    void runGame(int durationSeconds = 30) {
        std::cout << "\nЗАПУСК ИГРЫ НА " << durationSeconds << " СЕКУНД..." << std::endl;
        std::cout << "Используется 3 потока:" << std::endl;
        std::cout << "1. Поток движения NPC" << std::endl;
        std::cout << "2. Поток обработки боев" << std::endl;
        std::cout << "3. Основной поток (вывод карты)" << std::endl;

        gameRunning = true;
        gameStartTime = std::chrono::steady_clock::now();

        // Запускаем два рабочих потока
        movementThread = std::thread(&GameWorld::movementThreadFunc, this);
        fightThread = std::thread(&GameWorld::fightThreadFunc, this);

        // Основной поток обрабатывает вывод карты
        mainThreadFunc(durationSeconds);

        // Ожидаем завершения рабочих потоков
        stopGame();

        showFinalResults(durationSeconds);
    }

private:
    // ПОТОК 1: Движение NPC и обнаружение боев
    void movementThreadFunc() {
        while (gameRunning) {
            {
                std::shared_lock<std::shared_mutex> lock(npcsMutex);

                for (auto& npc : npcs) {
                    if (npc->isAlive()) {
                        // Движение NPC
                        moveNPC(npc);

                        // Проверка расстояния для боя с другими NPC
                        for (auto& other : npcs) {
                            if (other != npc && other->isAlive()) {
                                checkForFight(npc, other);
                            }
                        }
                    }
                }
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    // ПОТОК 2: Обработка боев
    void fightThreadFunc() {
        while (gameRunning) {
            FightTask task;
            bool hasTask = false;

            {
                std::lock_guard<std::mutex> lock(fightQueueMutex);
                if (!fightQueue.empty()) {
                    task = fightQueue.front();
                    fightQueue.pop();
                    hasTask = true;
                }
            }

            if (hasTask) {
                processFight(task);
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }

    // ПОТОК 3: Основной поток (вывод карты)
    void mainThreadFunc(int durationSeconds) {
        auto lastPrintTime = gameStartTime;

        while (gameRunning) {
            auto currentTime = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                currentTime - gameStartTime).count();

            // Проверка времени завершения
            if (elapsed >= durationSeconds) {
                gameRunning = false;
                break;
            }

            // Вывод карты раз в секунду
            auto timeSincePrint = std::chrono::duration_cast<std::chrono::milliseconds>(
                currentTime - lastPrintTime).count();

            if (timeSincePrint >= 1000) {
                printMap();
                lastPrintTime = currentTime;

                std::cout << "Осталось: " << (durationSeconds - elapsed) << " сек" << std::endl;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    void moveNPC(std::shared_ptr<NPC> npc) {
        if (!npc->isAlive()) return;

        auto& gen = NPC::getGen();
        std::uniform_int_distribution<> dirDist(-1, 1);
        std::uniform_int_distribution<> moveDist(0, npc->getMoveDistance());

        int dx = dirDist(gen);
        int dy = dirDist(gen);
        int distance = moveDist(gen);

        int newX = npc->getX() + dx * distance;
        int newY = npc->getY() + dy * distance;

        // Проверка границ карты
        newX = std::max(0, std::min(newX, mapWidth - 1));
        newY = std::max(0, std::min(newY, mapHeight - 1));

        npc->move(newX, newY);
    }

    void checkForFight(std::shared_ptr<NPC> npc1, std::shared_ptr<NPC> npc2) {
        int dx = npc1->getX() - npc2->getX();
        int dy = npc1->getY() - npc2->getY();
        double distance = std::sqrt(dx*dx + dy*dy);

        int killDistance = std::min(npc1->getKillDistance(), npc2->getKillDistance());

        if (distance <= killDistance) {
            bool can1Kill2 = npc1->fight(*npc2);
            bool can2Kill1 = npc2->fight(*npc1);

            if (can1Kill2 || can2Kill1) {
                // Создаем задачу для потока боев
                FightTask task{npc1, npc2, can1Kill2, can2Kill1};

                std::lock_guard<std::mutex> lock(fightQueueMutex);
                fightQueue.push(task);
            }
        }
    }

    void processFight(const FightTask& task) {
        if (!task.attacker->isAlive() || !task.defender->isAlive()) return;

        int attack1 = task.attacker->rollDice();
        int defense2 = task.defender->rollDice();
        int attack2 = task.defender->rollDice();
        int defense1 = task.attacker->rollDice();

        std::stringstream ss;
        ss << "\n[БОЙ] " << task.attacker->getName() << " vs " << task.defender->getName();
        ss << "\n  " << task.attacker->getName() << ": атака=" << attack1 << ", защита=" << defense1;
        ss << "\n  " << task.defender->getName() << ": атака=" << attack2 << ", защита=" << defense2;

        bool killed = false;

        if (task.canAttackerKill && attack1 > defense2) {
            task.defender->kill();
            aliveCount--;
            ss << "\n  " << task.attacker->getName() << " УБИЛ " << task.defender->getName();
            killed = true;
        }

        if (task.canDefenderKill && attack2 > defense1) {
            task.attacker->kill();
            aliveCount--;
            ss << "\n  " << task.defender->getName() << " УБИЛ " << task.attacker->getName();
            killed = true;
        }

        if (!killed) {
            ss << "\n  НИЧЬЯ";
        }

        observer->update(ss.str());
    }

    void printMap() const {
        std::shared_lock<std::shared_mutex> npcsLock(npcsMutex);

        // Создаем мини-карту
        const int DISPLAY_WIDTH = 40;
        const int DISPLAY_HEIGHT = 20;
        std::vector<std::vector<char>> display(DISPLAY_HEIGHT, std::vector<char>(DISPLAY_WIDTH, '.'));

        int bandits = 0, orcs = 0, werewolves = 0;

        for (const auto& npc : npcs) {
            if (npc->isAlive()) {
                switch (npc->getType()) {
                    case NPC::Type::Bandit: bandits++; break;
                    case NPC::Type::Orc: orcs++; break;
                    case NPC::Type::Werewolf: werewolves++; break;
                }

                int dispX = (npc->getX() * DISPLAY_WIDTH) / mapWidth;
                int dispY = (npc->getY() * DISPLAY_HEIGHT) / mapHeight;

                if (dispX >= 0 && dispX < DISPLAY_WIDTH && dispY >= 0 && dispY < DISPLAY_HEIGHT) {
                    char symbol;
                    switch (npc->getType()) {
                        case NPC::Type::Bandit: symbol = 'B'; break;
                        case NPC::Type::Orc: symbol = 'O'; break;
                        case NPC::Type::Werewolf: symbol = 'W'; break;
                    }
                    display[dispY][dispX] = symbol;
                }
            }
        }

        std::cout << "\n========================================" << std::endl;
        std::cout << "              КАРТА ИГРЫ              " << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "Размер: " << mapWidth << "x" << mapHeight
                  << " | Живых: " << aliveCount << std::endl;
        std::cout << "B:" << bandits << " O:" << orcs << " W:" << werewolves << std::endl;

        // Вывод мини-карты
        std::cout << std::endl;
        for (int y = 0; y < DISPLAY_HEIGHT; ++y) {
            for (int x = 0; x < DISPLAY_WIDTH; ++x) {
                std::cout << display[y][x];
            }
            std::cout << std::endl;
        }
        std::cout << std::string(DISPLAY_WIDTH, '=') << std::endl;
    }

    void stopGame() {
        gameRunning = false;

        if (movementThread.joinable()) {
            movementThread.join();
        }

        if (fightThread.joinable()) {
            fightThread.join();
        }
    }

    void showFinalResults(int durationSeconds) {
        std::shared_lock<std::shared_mutex> npcsLock(npcsMutex);

        std::cout << "\n========================================" << std::endl;
        std::cout << "           ИГРА ЗАВЕРШЕНА!           " << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << "Время: " << durationSeconds << " секунд" << std::endl;

        int alive = 0;
        std::cout << "\nВЫЖИВШИЕ:" << std::endl;
        std::cout << "----------------------------------------" << std::endl;

        for (const auto& npc : npcs) {
            if (npc->isAlive()) {
                alive++;
                std::cout << alive << ". " << npc->getName()
                         << " (" << npc->getTypeName() << ")"
                         << " @ (" << npc->getX() << "," << npc->getY() << ")" << std::endl;
            }
        }

        if (alive == 0) {
            std::cout << "Все погибли!" << std::endl;
        } else {
            std::cout << "Всего выжило: " << alive << " NPC" << std::endl;
        }
    }

private:
    // Данные игры
    int mapWidth, mapHeight;
    std::vector<std::shared_ptr<NPC>> npcs;

    // Очередь задач для боев
    std::queue<FightTask> fightQueue;

    // Синхронизация
    mutable std::shared_mutex npcsMutex;
    mutable std::mutex fightQueueMutex;

    // Потоки
    std::atomic<bool> gameRunning{false};
    std::atomic<int> aliveCount{0};
    std::chrono::steady_clock::time_point gameStartTime;

    std::thread movementThread;  // Поток 1: движение
    std::thread fightThread;     // Поток 2: бои
    // Поток 3: основной (выполняется в mainThreadFunc)

    std::unique_ptr<Observer> observer;
};

#endif