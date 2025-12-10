#ifndef NPC_H
#define NPC_H

#include <string>
#include <memory>
#include <random>
#include <iostream>
#include <stdexcept>
#include <cmath>

// Базовый класс NPC
class NPC {
public:
    enum class Type { Bandit, Orc, Werewolf };

    NPC(const std::string& name, int x, int y, Type type)
        : name(name), x(x), y(y), type(type), alive(true) {}

    virtual ~NPC() = default;

    std::string getName() const { return name; }
    int getX() const { return x; }
    int getY() const { return y; }
    Type getType() const { return type; }

    // Чисто виртуальные методы
    virtual std::string getTypeName() const = 0;
    virtual bool fight(const NPC& other) const = 0;
    virtual int getKillDistance() const = 0;
    virtual int getMoveDistance() const = 0;

    bool isAlive() const { return alive; }
    void kill() { alive = false; }
    void move(int newX, int newY) { x = newX; y = newY; }

    int rollDice() const {
        std::uniform_int_distribution<> dis(1, 6);
        return dis(getGen());
    }

    // Статический генератор случайных чисел
    static std::mt19937& getGen() {
        static std::mt19937 gen(rd());
        return gen;
    }

    void save(std::ostream& os) const {
        os << static_cast<int>(type) << " " << name << " " << x << " " << y << "\n";
    }

protected:
    std::string name;
    int x, y;
    Type type;
    bool alive;

    static std::random_device rd;
};

// Инициализация статического члена
std::random_device NPC::rd;

// Класс Разбойник
class Bandit : public NPC {
public:
    Bandit(const std::string& name, int x, int y) : NPC(name, x, y, Type::Bandit) {}

    std::string getTypeName() const override { return "Разбойник"; }

    bool fight(const NPC& other) const override {
        switch (other.getType()) {
            case Type::Bandit:   return false;
            case Type::Orc:      return false;
            case Type::Werewolf: return true;
        }
        return false;
    }

    int getKillDistance() const override { return 10; }
    int getMoveDistance() const override { return 10; }
};

// Класс Орк
class Orc : public NPC {
public:
    Orc(const std::string& name, int x, int y) : NPC(name, x, y, Type::Orc) {}

    std::string getTypeName() const override { return "Орк"; }

    bool fight(const NPC& other) const override {
        switch (other.getType()) {
            case Type::Bandit:   return true;
            case Type::Orc:      return false;
            case Type::Werewolf: return true;
        }
        return false;
    }

    int getKillDistance() const override { return 10; }
    int getMoveDistance() const override { return 20; }
};

// Класс Оборотень
class Werewolf : public NPC {
public:
    Werewolf(const std::string& name, int x, int y) : NPC(name, x, y, Type::Werewolf) {}

    std::string getTypeName() const override { return "Оборотень"; }

    bool fight(const NPC& other) const override {
        switch (other.getType()) {
            case Type::Bandit:   return true;
            case Type::Orc:      return false;
            case Type::Werewolf: return false;
        }
        return false;
    }

    int getKillDistance() const override { return 5; }
    int getMoveDistance() const override { return 40; }
};

// Фабрика NPC
class NPCFactory {
public:
    static std::unique_ptr<NPC> createNPC(NPC::Type type, const std::string& name, int x, int y) {
        switch (type) {
            case NPC::Type::Bandit:
                return std::make_unique<Bandit>(name, x, y);
            case NPC::Type::Orc:
                return std::make_unique<Orc>(name, x, y);
            case NPC::Type::Werewolf:
                return std::make_unique<Werewolf>(name, x, y);
            default:
                throw std::invalid_argument("Неизвестный тип NPC");
        }
    }
};

#endif