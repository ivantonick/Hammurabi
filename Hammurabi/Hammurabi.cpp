#include <clocale>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>

// Основные константы игры
constexpr int TOTAL_ROUNDS = 10;
constexpr int INITIAL_POPULATION = 100;
constexpr int INITIAL_WHEAT = 2800;
constexpr int INITIAL_ACRES = 1000;

constexpr int MIN_LAND_PRICE = 17;
constexpr int MAX_LAND_PRICE = 26;

constexpr int WHEAT_PER_PERSON = 20;
constexpr int MAX_ACRES_PER_PERSON = 10;

constexpr double MAX_RATS_RATIO = 0.07;
constexpr int PLAGUE_CHANCE_PERCENT = 15;
constexpr double STARVATION_DEFEAT_PERCENT = 45.0;

const char* SAVE_FILENAME = "hammurabi_save.txt";

// Модификатор урожайности (дополнительный параметр экономической модели)
enum class Season {
    Normal = 0,   // Обычный год: 1–6 бушелей с акра
    Drought = 1,  // Засуха: 1–4 бушеля с акра
    Fertile = 2   // Плодородный сезон: 2–6 бушелей с акра
};

struct GameState {
    int round = 1;
    int population = INITIAL_POPULATION;
    int wheat = INITIAL_WHEAT;
    int acres = INITIAL_ACRES;
    int landPrice = 20;

    // События предыдущего раунда для отчёта советника
    int lastStarved = 0;
    int lastArrived = 0;
    bool lastPlague = false;
    int lastHarvested = 0;
    int lastWheatPerAcre = 0;
    int lastRatsAte = 0;

    // Накопленный процент умерших от голода (для расчёта среднего P)
    double totalStarvedPercent = 0.0;

    // Прогноз урожайности на предстоящий сбор
    Season nextSeason = Season::Normal;
};

int randomInt(int minVal, int maxVal) {
    if (maxVal <= minVal) {
        return minVal;
    }
    unsigned int range = static_cast<unsigned int>(maxVal - minVal + 1);
    unsigned int r = (static_cast<unsigned int>(std::rand()) << 15) ^ static_cast<unsigned int>(std::rand());
    return minVal + static_cast<int>(r % range);
}

// Расход пшеницы на семена: 0.5 бушеля на акр (с округлением вверх).
// Если преподаватель требует строго 5 бушелей на акр по тексту методички, замените на: return plantAcres * 5;
int calcSeedCost(int plantAcres) {
    return (plantAcres + 1) / 2;
}

Season generateSeason() {
    int roll = randomInt(1, 100);
    if (roll <= 30) {
        return Season::Drought;
    }
    if (roll <= 60) {
        return Season::Fertile;
    }
    return Season::Normal;
}

GameState createNewGame() {
    GameState state;
    state.landPrice = randomInt(MIN_LAND_PRICE, MAX_LAND_PRICE);
    state.nextSeason = generateSeason();
    return state;
}

bool saveGame(const GameState& state) {
    std::ofstream out(SAVE_FILENAME);
    if (!out.is_open()) {
        return false;
    }

    out.precision(10);
    out << state.round << '\n'
        << state.population << '\n'
        << state.wheat << '\n'
        << state.acres << '\n'
        << state.landPrice << '\n'
        << state.lastStarved << '\n'
        << state.lastArrived << '\n'
        << (state.lastPlague ? 1 : 0) << '\n'
        << state.lastHarvested << '\n'
        << state.lastWheatPerAcre << '\n'
        << state.lastRatsAte << '\n'
        << state.totalStarvedPercent << '\n'
        << static_cast<int>(state.nextSeason) << '\n';

    return out.good();
}

bool loadGame(GameState& state) {
    std::ifstream in(SAVE_FILENAME);
    if (!in.is_open()) {
        return false;
    }

    int plagueInt = 0;
    int seasonInt = 0;

    if (!(in >> state.round
        >> state.population
        >> state.wheat
        >> state.acres
        >> state.landPrice
        >> state.lastStarved
        >> state.lastArrived
        >> plagueInt
        >> state.lastHarvested
        >> state.lastWheatPerAcre
        >> state.lastRatsAte
        >> state.totalStarvedPercent
        >> seasonInt)) {
        return false;
    }

    if (state.round < 1 || state.round > TOTAL_ROUNDS ||
        state.population <= 0 || state.wheat < 0 || state.acres < 0 ||
        seasonInt < 0 || seasonInt > 2) {
        return false;
    }

    state.lastPlague = (plagueInt != 0);
    state.nextSeason = static_cast<Season>(seasonInt);
    return true;
}

void clearSaveFile() {
    std::ofstream out(SAVE_FILENAME, std::ios::trunc);
}

int readInt(const char* prompt) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(10000, '\n');
            return value;
        }
        if (std::cin.eof()) {
            std::exit(0);
        }
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cout << "О повелитель, введи целое число!\n";
    }
}

void printSeasonForecast(Season season) {
    switch (season) {
    case Season::Drought:
        std::cout << "Прогноз жрецов: в следующем году ожидается засуха — урожай будет скудным.\n";
        break;
    case Season::Fertile:
        std::cout << "Прогноз жрецов: грядёт плодородный разлив Нила — урожай обещает быть богатым.\n";
        break;
    case Season::Normal:
        std::cout << "Прогноз жрецов: следующий год ожидается обычным, без засух и небывалых разливов.\n";
        break;
    }
}

void printRoundReport(const GameState& state, bool showNextYearForecast) {
    std::cout << "\n============================================================\n";
    std::cout << "Мой повелитель, соизволь поведать тебе\n";

    if (showNextYearForecast) {
        std::cout << "в году " << state.round << " твоего высочайшего правления\n";
    }
    else {
        std::cout << "по итогам " << TOTAL_ROUNDS << "-го года твоего высочайшего правления\n";
    }

    if (state.round > 1 || !showNextYearForecast) {
        if (state.lastStarved > 0 && state.lastArrived > 0) {
            std::cout << state.lastStarved << " человек умерли с голоду, и "
                << state.lastArrived << " человек прибыли в наш великий город;\n";
        }
        else if (state.lastStarved > 0) {
            std::cout << state.lastStarved << " человек умерли с голоду;\n";
        }
        else if (state.lastArrived > 0) {
            std::cout << state.lastArrived << " человек прибыли в наш великий город;\n";
        }

        if (state.lastPlague) {
            std::cout << "Чума уничтожила половину населения;\n";
        }

        std::cout << "Население города сейчас составляет " << state.population << " человек;\n";
        std::cout << "Мы собрали " << state.lastHarvested << " бушелей пшеницы, по "
            << state.lastWheatPerAcre << " бушеля с акра;\n";
        std::cout << "Крысы истребили " << state.lastRatsAte << " бушелей пшеницы, оставив "
            << state.wheat << " бушелей в амбарах;\n";
    }
    else {
        std::cout << "Население города сейчас составляет " << state.population << " человек;\n";
        std::cout << "В закромах города сейчас " << state.wheat << " бушелей пшеницы;\n";
    }

    std::cout << "Город сейчас занимает " << state.acres << " акров;\n";

    if (showNextYearForecast) {
        std::cout << "1 акр земли стоит сейчас " << state.landPrice << " бушелей.\n";
        printSeasonForecast(state.nextSeason);
    }
    std::cout << "============================================================\n";
}

void getPlayerOrders(const GameState& state,
    int& buyAcres,
    int& sellAcres,
    int& eatWheat,
    int& plantAcres) {
    int currentWheat = state.wheat;
    int currentAcres = state.acres;

    std::cout << "Что пожелаешь, повелитель?\n";

    // 1. Покупка земли
    while (true) {
        buyAcres = readInt("Сколько акров земли повелеваешь купить? ");
        long long cost = static_cast<long long>(buyAcres) * state.landPrice;
        if (buyAcres >= 0 && cost <= currentWheat) {
            currentWheat -= static_cast<int>(cost);
            currentAcres += buyAcres;
            std::cout << "-> Остаток пшеницы в амбарах: " << currentWheat
                << " бушелей (земли: " << currentAcres << " акров).\n";
            break;
        }
        std::cout << "О, повелитель, пощади нас! У нас только "
            << currentWheat << " бушелей пшеницы!\n";
    }

    // 2. Продажа земли
    while (true) {
        sellAcres = readInt("Сколько акров земли повелеваешь продать? ");
        if (sellAcres >= 0 && sellAcres <= currentAcres) {
            currentWheat += sellAcres * state.landPrice;
            currentAcres -= sellAcres;
            std::cout << "-> Остаток пшеницы в амбарах: " << currentWheat
                << " бушелей (земли: " << currentAcres << " акров).\n";
            break;
        }
        std::cout << "О, повелитель, пощади нас! У нас только "
            << currentAcres << " акров земли!\n";
    }

    // 3. Выделение пшеницы на еду
    while (true) {
        eatWheat = readInt("Сколько бушелей пшеницы повелеваешь съесть? ");
        if (eatWheat >= 0 && eatWheat <= currentWheat) {
            currentWheat -= eatWheat;
            std::cout << "-> Остаток пшеницы в амбарах: " << currentWheat << " бушелей.\n";
            break;
        }
        std::cout << "О, повелитель, пощади нас! У нас только "
            << currentWheat << " бушелей пшеницы!\n";
    }

    // 4. Посев пшеницы
    while (true) {
        plantAcres = readInt("Сколько акров земли повелеваешь засеять? ");
        long long maxByWorkers = static_cast<long long>(state.population) * MAX_ACRES_PER_PERSON;
        long long seedCost = (plantAcres >= 0) ? calcSeedCost(plantAcres) : -1;

        if (plantAcres >= 0 &&
            plantAcres <= currentAcres &&
            plantAcres <= maxByWorkers &&
            seedCost <= currentWheat) {
            currentWheat -= static_cast<int>(seedCost);
            std::cout << "-> Остаток пшеницы в амбарах: " << currentWheat << " бушелей.\n";
            break;
        }
        std::cout << "О, повелитель, пощади нас! У нас только "
            << state.population << " человек, "
            << currentWheat << " бушелей пшеницы и "
            << currentAcres << " акров земли!\n";
    }
}

bool simulateRound(GameState& state,
    int buyAcres,
    int sellAcres,
    int eatWheat,
    int plantAcres) {
    // 1. Применяем приказы игрока (торговля землёй, еда, посев)
    int seedCost = calcSeedCost(plantAcres);
    state.acres = state.acres + buyAcres - sellAcres;
    state.wheat = state.wheat
        - buyAcres * state.landPrice
        + sellAcres * state.landPrice
        - eatWheat
        - seedCost;

    // 2. Сбор урожая с учётом модификатора урожайности
    int minYield = 1;
    int maxYield = 6;
    if (state.nextSeason == Season::Drought) {
        minYield = 1;
        maxYield = 4;
    }
    else if (state.nextSeason == Season::Fertile) {
        minYield = 2;
        maxYield = 6;
    }

    int wheatPerAcre = randomInt(minYield, maxYield);
    int harvested = plantAcres * wheatPerAcre;
    state.wheat += harvested;

    // 3. Крысы съедают от 0 до 7% имеющейся пшеницы с учётом сборов
    int maxRats = static_cast<int>(state.wheat * MAX_RATS_RATIO);
    int ratsAte = (maxRats > 0) ? randomInt(0, maxRats) : 0;
    state.wheat -= ratsAte;

    // 4. Чума (вероятность 15%, уменьшает население наполовину с округлением вниз)
    bool plague = (randomInt(1, 100) <= PLAGUE_CHANCE_PERCENT);
    if (plague) {
        state.population /= 2;
    }

    state.lastHarvested = harvested;
    state.lastWheatPerAcre = wheatPerAcre;
    state.lastRatsAte = ratsAte;
    state.lastPlague = plague;
    state.lastStarved = 0;
    state.lastArrived = 0;

    if (state.population <= 0) {
        std::cout << "\nЧума унесла последних жителей города. Ваше правление окончено.\n";
        return false;
    }

    // 5. Подсчёт жертв голода (после чумы)
    int popBeforeStarvation = state.population;
    int fedPeople = eatWheat / WHEAT_PER_PERSON;
    int starved = (fedPeople < state.population) ? (state.population - fedPeople) : 0;
    double starvedPercent = (static_cast<double>(starved) / popBeforeStarvation) * 100.0;

    state.population -= starved;
    state.lastStarved = starved;
    state.totalStarvedPercent += starvedPercent;

    if (starvedPercent > STARVATION_DEFEAT_PERCENT) {
        std::cout << std::fixed;
        std::cout.precision(1);
        std::cout << "\nОт голода умерло " << starved << " человек ("
            << starvedPercent << "% населения) — более 45% за один год!\n"
            << "Народ восстал и сверг вас. Вы проиграли.\n";
        return false;
    }

    if (state.population <= 0) {
        std::cout << "\nВсё население города вымерло от голода. Вы проиграли.\n";
        return false;
    }

    // 6. Прибытие новых жителей
    long long arrivedCalc = starved / 2
        + static_cast<long long>(5 - wheatPerAcre) * state.wheat / 600
        + 1;
    if (arrivedCalc < 0) {
        arrivedCalc = 0;
    }
    else if (arrivedCalc > 50) {
        arrivedCalc = 50;
    }

    int arrived = static_cast<int>(arrivedCalc);
    state.population += arrived;
    state.lastArrived = arrived;

    return true;
}

void printFinalVerdict(const GameState& state) {
    double P = state.totalStarvedPercent / TOTAL_ROUNDS;
    double L = static_cast<double>(state.acres) / state.population;

    std::cout << "\n==================== ИТОГИ ПРАВЛЕНИЯ ====================\n";
    std::cout << "Завершены все " << TOTAL_ROUNDS << " лет вашего правления!\n";
    std::cout << "Итоговое население: " << state.population << " человек\n";
    std::cout << "Земли во владении: " << state.acres << " акров\n";
    std::cout << "Пшеницы в амбарах: " << state.wheat << " бушелей\n";

    std::cout << std::fixed;
    std::cout.precision(2);
    std::cout << "Среднегодовой процент умерших от голода (P): " << P << "%\n";
    std::cout << "Количество акров земли на одного жителя (L): " << L << "\n\n";

    if (P > 33.0 && L < 7.0) {
        std::cout << "Оценка: Плохо\n"
            << "«Из-за вашей некомпетентности в управлении, народ устроил бунт, "
            << "и изгнал вас из города. Теперь вы вынуждены влачить жалкое "
            << "существование в изгнании»\n";
    }
    else if (P > 10.0 && L < 9.0) {
        std::cout << "Оценка: Удовлетворительно\n"
            << "«Вы правили железной рукой, подобно Нерону и Ивану Грозному. "
            << "Народ вздохнул с облегчением, и никто больше не желает видеть "
            << "вас правителем»\n";
    }
    else if (P > 3.0 && L < 10.0) {
        std::cout << "Оценка: Хорошо\n"
            << "«Вы справились вполне неплохо, у вас, конечно, есть недоброжелатели, "
            << "но многие хотели бы увидеть вас во главе города снова»\n";
    }
    else {
        std::cout << "Оценка: Отлично\n"
            << "«Фантастика! Карл Великий, Дизраэли и Джефферсон вместе "
            << "не справились бы лучше»\n";
    }
    std::cout << "=========================================================\n";
}

int main() {
    std::setlocale(LC_ALL, "Russian");
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    std::cout << "=== ХАММУРАПИ — ПРАВИТЕЛЬ ЕГИПТА ===\n";

    GameState state;
    GameState loadedState;
    if (loadGame(loadedState)) {
        std::cout << "Обнаружено сохранённое правление (год " << loadedState.round << ").\n";
        int choice = 0;
        while (true) {
            choice = readInt("Продолжить предыдущую игру (1) или начать заново (2)? ");
            if (choice == 1) {
                state = loadedState;
                break;
            }
            if (choice == 2) {
                state = createNewGame();
                break;
            }
            std::cout << "Введите 1 или 2.\n";
        }
    }
    else {
        state = createNewGame();
    }

    bool survivedAllRounds = true;

    while (state.round <= TOTAL_ROUNDS) {
        // Автосохранение в начале каждого раунда
        saveGame(state);

        printRoundReport(state, true);

        int action = -1;
        while (action != 0 && action != 1) {
            action = readInt("Введите 1, чтобы отдать приказы, или 0, чтобы выйти (прогресс сохранён): ");
        }

        if (action == 0) {
            saveGame(state);
            std::cout << "Прогресс сохранён в файл " << SAVE_FILENAME << ". До скорой встречи, повелитель!\n";
            return 0;
        }

        int buyAcres = 0;
        int sellAcres = 0;
        int eatWheat = 0;
        int plantAcres = 0;
        getPlayerOrders(state, buyAcres, sellAcres, eatWheat, plantAcres);

        if (!simulateRound(state, buyAcres, sellAcres, eatWheat, plantAcres)) {
            survivedAllRounds = false;
            break;
        }

        if (state.round == TOTAL_ROUNDS) {
            printRoundReport(state, false);
            break;
        }

        state.round++;
        state.landPrice = randomInt(MIN_LAND_PRICE, MAX_LAND_PRICE);
        state.nextSeason = generateSeason();
    }

    if (survivedAllRounds) {
        printFinalVerdict(state);
    }

    // Очищаем сохранение после завершения партии
    clearSaveFile();
    return 0;
}