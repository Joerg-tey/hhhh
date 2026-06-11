#include <iostream>
#include <string>
#include <vector>
#include <clocale>
using namespace std;

struct Guest {
    int         id;
    string      name;
    string      contact;
    string      passport;
};

struct Booking {
    int         id;
    int         roomNumber;
    int         guestId;
    string      checkIn;   
    string      checkOut;
    double      totalCost;
    bool        isPaid;
};

class Room {
protected:
    int    number;
    double basePrice;
    bool   hasAC;
    bool   hasMinibar;

public:
    Room(int num, double price, bool ac, bool minibar)
        : number(num), basePrice(price), hasAC(ac), hasMinibar(minibar) {
    }

    virtual string getType() const = 0;

    virtual void printInfo() const {
        cout << "[Комната #" << number << "] "
            << "Тип: " << getType()
            << " | Цена: " << basePrice << " руб/ночь"
            << " | AC: " << (hasAC ? "да" : "нет")
            << " | Мини-бар: " << (hasMinibar ? "да" : "нет")
            << endl;
    }

    virtual ~Room() {
        cout << "  [~] Комната #" << number << " удалена из памяти" << endl;
    }

    int    getNumber()   const { return number; }
    double getBasePrice()const { return basePrice; }
    bool   getHasAC()    const { return hasAC; }
    bool   getHasMinibar()const { return hasMinibar; }
};

class StandardRoom : public Room {
public:
    StandardRoom(int num, double price, bool ac, bool minibar)
        : Room(num, price, ac, minibar) {
    }

    string getType() const override { return "Стандарт"; }

    void printInfo() const override {
        cout << "[Стандарт #" << number << "] "
            << basePrice << " руб/ночь"
            << " | AC: " << (hasAC ? "да" : "нет")
            << endl;
    }
};

class DeluxeRoom : public Room {
private:
    bool hasJacuzzi;
public:
    DeluxeRoom(int num, double price, bool ac, bool minibar, bool jacuzzi)
        : Room(num, price, ac, minibar), hasJacuzzi(jacuzzi) {
    }

    string getType() const override { return "Делюкс"; }

    void printInfo() const override {
        cout << "[Делюкс  #" << number << "] "
            << basePrice << " руб/ночь"
            << " | AC: " << (hasAC ? "да" : "нет")
            << " | Мини-бар: " << (hasMinibar ? "да" : "нет")
            << " | Джакузи: " << (hasJacuzzi ? "да" : "нет")
            << endl;
    }
};

class SuiteRoom : public Room {
private:
    int floors;
public:
    SuiteRoom(int num, double price, bool ac, bool minibar, int f)
        : Room(num, price, ac, minibar), floors(f) {
    }

    string getType() const override { return "Сюит"; }

    void printInfo() const override {
        cout << "[Сюит    #" << number << "] "
            << basePrice << " руб/ночь"
            << " | AC: " << (hasAC ? "да" : "нет")
            << " | Мини-бар: " << (hasMinibar ? "да" : "нет")
            << " | Уровней: " << floors
            << endl;
    }
};

class RoomRepository {
    vector<Room*> rooms;
public:
    ~RoomRepository() {
        cout << "\nОсвобождение памяти комнат:" << endl;
        for (Room* r : rooms) delete r;
    }

    void add(Room* room) { rooms.push_back(room); }

    Room* findByNumber(int num) const {
        for (Room* r : rooms)
            if (r->getNumber() == num) return r;
        return nullptr;
    }

    vector<Room*> getAvailable(const vector<Booking>& bookings,
        const string& in, const string& out) const {
        vector<Room*> result;
        for (Room* r : rooms) {
            bool busy = false;
            for (const Booking& b : bookings) {
                if (b.roomNumber == r->getNumber()) {
                    if (!(out <= b.checkIn || in >= b.checkOut)) {
                        busy = true;
                        break;
                    }
                }
            }
            if (!busy) result.push_back(r);
        }
        return result;
    }

    const vector<Room*>& getAll() const { return rooms; }
};

class GuestRepository {
    vector<Guest> guests;
    int nextId = 1;
public:
    int add(const string& name, const string& contact, const string& passport) {
        guests.push_back({ nextId, name, contact, passport });
        return nextId++;
    }

    Guest* findById(int id) {
        for (Guest& g : guests)
            if (g.id == id) return &g;
        return nullptr;
    }

    const vector<Guest>& getAll() const { return guests; }
};

class BookingRepository {
    vector<Booking> bookings;
    int nextId = 1;
public:
    int add(const Booking& b) {
        Booking nb = b;
        nb.id = nextId++;
        bookings.push_back(nb);
        return nb.id;
    }

    Booking* findById(int id) {
        for (Booking& b : bookings)
            if (b.id == id) return &b;
        return nullptr;
    }

    vector<Booking*> findByGuest(int guestId) {
        vector<Booking*> res;
        for (Booking& b : bookings)
            if (b.guestId == guestId) res.push_back(&b);
        return res;
    }

    const vector<Booking>& getAll() const { return bookings; }
};

class BookingService {
    RoomRepository& roomRepo;
    GuestRepository& guestRepo;
    BookingRepository& bookingRepo;

    int nightsBetween(const string& in, const string& out) const {
        int yIn = stoi(in.substr(0, 4)), mIn = stoi(in.substr(5, 2)), dIn = stoi(in.substr(8, 2));
        int yOut = stoi(out.substr(0, 4)), mOut = stoi(out.substr(5, 2)), dOut = stoi(out.substr(8, 2));
        auto toDays = [](int y, int m, int d) {
            int mon[] = { 0,31,59,90,120,151,181,212,243,273,304,334 };
            return y * 365 + mon[m - 1] + d;
            };
        return toDays(yOut, mOut, dOut) - toDays(yIn, mIn, dIn);
    }

public:
    BookingService(RoomRepository& rr, GuestRepository& gr, BookingRepository& br)
        : roomRepo(rr), guestRepo(gr), bookingRepo(br) {
    }

    int createBooking(int roomNum, int guestId,
        const string& in, const string& out) {
        Room* room = roomRepo.findByNumber(roomNum);
        Guest* guest = guestRepo.findById(guestId);

        if (!room) { cout << "Ошибка: комната #" << roomNum << " не найдена.\n"; return -1; }
        if (!guest) { cout << "Ошибка: гость #" << guestId << " не найден.\n"; return -1; }

        auto avail = roomRepo.getAvailable(bookingRepo.getAll(), in, out);
        bool found = false;
        for (Room* r : avail) if (r->getNumber() == roomNum) { found = true; break; }
        if (!found) { cout << "Ошибка: комната #" << roomNum << " занята на эти даты.\n"; return -1; }

        int nights = nightsBetween(in, out);
        if (nights <= 0) { cout << "Ошибка: неверные даты.\n"; return -1; }

        double extra = 0;
        if (room->getHasAC())      extra += 300;
        if (room->getHasMinibar()) extra += 500;

        Booking b;
        b.roomNumber = roomNum;
        b.guestId = guestId;
        b.checkIn = in;
        b.checkOut = out;
        b.totalCost = (room->getBasePrice() + extra) * nights;
        b.isPaid = false;

        int id = bookingRepo.add(b);
        cout << "Бронирование #" << id << " создано. "
            << "Стоимость: " << b.totalCost << " руб. ("
            << nights << " ночей)\n";
        return id;
    }

    bool cancelBooking(int bookingId) {
        Booking* b = bookingRepo.findById(bookingId);
        if (!b) { cout << "Бронирование #" << bookingId << " не найдено.\n"; return false; }
        b->checkIn = b->checkOut = "CANCELLED";
        cout << "Бронирование #" << bookingId << " отменено.\n";
        return true;
    }

    vector<Room*> getAvailableRooms(const string& in, const string& out) {
        return roomRepo.getAvailable(bookingRepo.getAll(), in, out);
    }
};

void showRoom(Room* room) {
    room->printInfo();
}

void printMenu() {
    cout << "\nОтель\n";
    cout << " 1. Показать все комнаты\n";
    cout << " 2. Доступные комнаты на период\n";
    cout << " 3. Зарегистрировать гостя\n";
    cout << " 4. Создать бронирование\n";
    cout << " 5. Отменить бронирование\n";
    cout << " 6. Список всех бронирований\n";
    cout << " 0. Выход\n";
    cout << "Выбор: ";
}

int main() {
    setlocale(LC_ALL, "Russian");

    RoomRepository    roomRepo;
    GuestRepository   guestRepo;
    BookingRepository bookingRepo;
    BookingService    service(roomRepo, guestRepo, bookingRepo);

    roomRepo.add(new StandardRoom(101, 3500, true, false));
    roomRepo.add(new StandardRoom(102, 3500, false, false));
    roomRepo.add(new DeluxeRoom(201, 6000, true, true, false));
    roomRepo.add(new DeluxeRoom(202, 7500, true, true, true));
    roomRepo.add(new SuiteRoom(301, 15000, true, true, 2));

    cout << "Все номера отеля\n";
    for (Room* r : roomRepo.getAll()) {
        showRoom(r);
    }

    int gid = guestRepo.add("Рустамов Хонор", "+7-967-112-13-00", "4512 345678");
    cout << "\nЗарегистрирован тестовый гость #" << gid << ": Рустамов Хонор\n";

    int choice = -1;
    while (choice != 0) {
        printMenu();
        cin >> choice;

        if (choice == 1) {
            cout << "\nВсе комнаты\n";
            for (Room* r : roomRepo.getAll()) showRoom(r);

        }
        else if (choice == 2) {
            string in, out;
            cout << "Дата заезда  (ГГГГ-ММ-ДД): "; cin >> in;
            cout << "Дата выезда  (ГГГГ-ММ-ДД): "; cin >> out;
            auto avail = service.getAvailableRooms(in, out);
            cout << "\nДоступно комнат: " << avail.size() << endl;
            for (Room* r : avail) showRoom(r);

        }
        else if (choice == 3) {
            string name, contact, passport;
            cout << "Имя: ";      cin.ignore(); getline(cin, name);
            cout << "Телефон: ";  getline(cin, contact);
            cout << "Паспорт: ";  getline(cin, passport);
            int id = guestRepo.add(name, contact, passport);
            cout << "Гость зарегистрирован под номером #" << id << endl;

        }
        else if (choice == 4) {
            int roomNum, guestId;
            string in, out;
            cout << "Номер комнаты: ";  cin >> roomNum;
            cout << "ID гостя: ";       cin >> guestId;
            cout << "Дата заезда  (ГГГГ-ММ-ДД): "; cin >> in;
            cout << "Дата выезда  (ГГГГ-ММ-ДД): "; cin >> out;
            service.createBooking(roomNum, guestId, in, out);

        }
        else if (choice == 5) {
            int bid;
            cout << "ID бронирования для отмены: "; cin >> bid;
            service.cancelBooking(bid);

        }
        else if (choice == 6) {
            cout << "\nВсе бронирования\n";
            for (const Booking& b : bookingRepo.getAll()) {
                cout << "Брон #" << b.id
                    << " | Комната #" << b.roomNumber
                    << " | Гость #" << b.guestId
                    << " | " << b.checkIn << " → " << b.checkOut
                    << " | " << b.totalCost << " руб."
                    << " | " << (b.isPaid ? "оплачено" : "не оплачено")
                    << endl;
            }

        }
        else if (choice != 0) {
            cout << "Неизвестная команда.\n";
        }
    }

    cout << "\nДо свидания!\n";
    return 0;
}
