#include "GameWorld.h"
#include <iostream>
#include <limits>

// Тест NPC
void testNPCs() {
    std::cout << "=== ТЕСТ NPC ===" << std::endl;

    auto bandit = NPCFactory::createNPC(NPC::Type::Bandit, "Bandit1", 10, 10);
    auto orc = NPCFactory::createNPC(NPC::Type::Orc, "Orc1", 20, 20);
    auto werewolf = NPCFactory::createNPC(NPC::Type::Werewolf, "Werewolf1", 30, 30);

    std::cout << "Создано 3 NPC:" << std::endl;
    std::cout << "1. " << bandit->getName() << " (" << bandit->getTypeName() << ")" << std::endl;
    std::cout << "2. " << orc->getName() << " (" << orc->getTypeName() << ")" << std::endl;
    std::cout << "3. " << werewolf->getName() << " (" << werewolf->getTypeName() << ")" << std::endl;

    std::cout << "\nПараметры:" << std::endl;
    std::cout << "Разбойник: убийство=" << bandit->getKillDistance()
              << ", ход=" << bandit->getMoveDistance() << std::endl;
    std::cout << "Орк: убийство=" << orc->getKillDistance()
              << ", ход=" << orc->getMoveDistance() << std::endl;
    std::cout << "Оборотень: убийство=" << werewolf->getKillDistance()
              << ", ход=" << werewolf->getMoveDistance() << std::endl;

    std::cout << "\nТест кубика: ";
    for (int i = 0; i < 3; i++) {
        std::cout << bandit->rollDice() << " ";
    }
    std::cout << std::endl;
}

// Меню
void displayMenu() {
    std::cout << "\n╔════════════════════════════════════╗" << std::endl;
    std::cout << "║     Balagur Fate - Асинхронная     ║" << std::endl;
    std::cout << "║         версия с потоками          ║" << std::endl;
    std::cout << "╚════════════════════════════════════╝" << std::endl;
    std::cout << "\n1. Стандартная игра (100x100, 50 NPC, 30 сек)" << std::endl;
    std::cout << "2. Быстрая игра (30x20, 15 NPC, 15 сек)" << std::endl;
    std::cout << "3. Настроить параметры" << std::endl;
    std::cout << "4. Тестирование NPC" << std::endl;
    std::cout << "0. Выход" << std::endl;
    std::cout << "Выберите: ";
}

void runStandardGame() {
    std::cout << "\n▶ СТАНДАРТНАЯ ИГРА" << std::endl;
    GameWorld world(100, 100);
    world.initialize(50);
    world.runGame(30);
}

void runQuickGame() {
    std::cout << "\n▶ БЫСТРАЯ ИГРА" << std::endl;
    GameWorld world(30, 20);
    world.initialize(15);
    world.runGame(15);
}

void runCustomGame() {
    int width, height, npcCount, duration;

    std::cout << "\n▶ НАСТРОЙКА ПАРАМЕТРОВ" << std::endl;

    std::cout << "Ширина карты (10-200): ";
    std::cin >> width;
    width = std::max(10, std::min(width, 200));

    std::cout << "Высота карты (10-200): ";
    std::cin >> height;
    height = std::max(10, std::min(height, 200));

    std::cout << "Количество NPC (2-100): ";
    std::cin >> npcCount;
    npcCount = std::max(2, std::min(npcCount, 100));

    std::cout << "Длительность (5-120 сек): ";
    std::cin >> duration;
    duration = std::max(5, std::min(duration, 120));

    std::cout << "\n▶ ЗАПУСК ИГРЫ" << std::endl;
    GameWorld world(width, height);
    world.initialize(npcCount);
    world.runGame(duration);
}

int main() {
    int choice;

    do {
        displayMenu();
        std::cin >> choice;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        try {
            switch (choice) {
                case 1:
                    runStandardGame();
                    break;
                case 2:
                    runQuickGame();
                    break;
                case 3:
                    runCustomGame();
                    break;
                case 4:
                    testNPCs();
                    break;
                case 0:
                    std::cout << "\nВыход." << std::endl;
                    break;
                default:
                    std::cout << "Неверный выбор." << std::endl;
            }
        } catch (const std::exception& e) {
            std::cerr << "Ошибка: " << e.what() << std::endl;
        }

    } while (choice != 0);

    return 0;
}