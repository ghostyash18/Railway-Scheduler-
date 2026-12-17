#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Abstract base class: inheritance starts with a common Train interface.
class Train {
private:
    int trainNumber;
    string name;
    string route;
    string scheduledTime;
    int delayMinutes;

protected:
    // Encapsulation: derived classes use controlled access to private data.
    int getDelayMinutes() const { return delayMinutes; }
    void addDelay(int minutes) { delayMinutes += minutes; }

public:
    Train(int number, const string& trainName, const string& trainRoute,
          const string& time, int delay = 0)
        : trainNumber(number), name(trainName), route(trainRoute),
          scheduledTime(time), delayMinutes(delay) {}

    virtual ~Train() = default;

    int getTrainNumber() const { return trainNumber; }
    const string& getName() const { return name; }
    const string& getRoute() const { return route; }
    const string& getScheduledTime() const { return scheduledTime; }

    // Polymorphism: every train type must implement its own delay behavior.
    virtual void calculateDelay(int blockDuration) = 0;
    virtual string getType() const = 0;

    virtual void display() const {
        cout << "Train No: " << trainNumber
             << " | Type: " << getType()
             << " | Name: " << name
             << " | Route: " << route
             << " | Scheduled: " << scheduledTime
             << " | Delay: " << delayMinutes << " minutes\n";
    }

    virtual string toFileRecord() const {
        return getType() + "|" + to_string(trainNumber) + "|" + name + "|" +
               route + "|" + scheduledTime + "|" + to_string(delayMinutes);
    }
};

class PassengerTrain : public Train {
public:
    PassengerTrain(int number, const string& name, const string& route,
                   const string& time, int delay = 0)
        : Train(number, name, route, time, delay) {}

    // Polymorphism: passenger trains receive priority and absorb half the block delay.
    void calculateDelay(int blockDuration) override {
        if (blockDuration > 0) {
            addDelay((blockDuration + 1) / 2);
        }
    }

    string getType() const override { return "Passenger"; }
};

class FreightTrain : public Train {
public:
    FreightTrain(int number, const string& name, const string& route,
                 const string& time, int delay = 0)
        : Train(number, name, route, time, delay) {}

    // Polymorphism: freight trains absorb the complete maintenance block delay.
    void calculateDelay(int blockDuration) override {
        if (blockDuration > 0) {
            addDelay(blockDuration);
        }
    }

    string getType() const override { return "Freight"; }
};

class SystemManager {
private:
    vector<unique_ptr<Train>> trains;
    const string fileName = "schedules.txt";

    static bool parseRecord(const string& record, vector<string>& fields) {
        string field;
        stringstream line(record);
        while (getline(line, field, '|')) {
            fields.push_back(field);
        }
        return fields.size() == 6;
    }

public:
    // File handling: load existing schedule records when the manager is created.
    void loadSchedules() {
        ifstream input(fileName);
        if (!input) {
            return;
        }

        string record;
        while (getline(input, record)) {
            vector<string> fields;
            if (!parseRecord(record, fields)) {
                continue;
            }

            try {
                int number = stoi(fields[1]);
                int delay = stoi(fields[5]);
                if (fields[0] == "Passenger") {
                    trains.push_back(make_unique<PassengerTrain>(
                        number, fields[2], fields[3], fields[4], delay));
                } else if (fields[0] == "Freight") {
                    trains.push_back(make_unique<FreightTrain>(
                        number, fields[2], fields[3], fields[4], delay));
                }
            } catch (const exception&) {
                // Ignore malformed records and keep loading valid schedules.
            }
        }
    }

    // File handling: overwrite the file with the current in-memory schedule.
    void saveSchedules() const {
        ofstream output(fileName);
        if (!output) {
            cerr << "Error: could not open " << fileName << " for writing.\n";
            return;
        }

        for (const auto& train : trains) {
            output << train->toFileRecord() << '\n';
        }
    }

    void addTrain(unique_ptr<Train> train) {
        trains.push_back(move(train));
        saveSchedules();
    }

    void displayAllTrains() const {
        if (trains.empty()) {
            cout << "No trains are currently scheduled.\n";
            return;
        }

        cout << "\n--- Scheduled Trains ---\n";
        for (const auto& train : trains) {
            // Polymorphism: the correct derived display/type behavior is called through Train.
            train->display();
        }
    }

    void applyMaintenanceBlock(int blockDuration) {
        for (auto& train : trains) {
            // Polymorphism: each object applies its own delay calculation.
            train->calculateDelay(blockDuration);
        }
        saveSchedules();
    }
};

int readInteger(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Please enter a valid number.\n";
    }
}

string readText(const string& prompt) {
    string value;
    cout << prompt;
    getline(cin, value);
    return value;
}

int main() {
    SystemManager manager;
    manager.loadSchedules();

    while (true) {
        cout << "\n===== Railway Transit & Maintenance Scheduler =====\n"
             << "1. Add a new train\n"
             << "2. View all scheduled trains\n"
             << "3. Input maintenance block duration\n"
             << "4. Exit\n";

        int choice = readInteger("Enter your choice: ");

        switch (choice) {
        case 1: {
            int type = readInteger("Enter train type (1 = Passenger, 2 = Freight): ");
            if (type != 1 && type != 2) {
                cout << "Invalid train type.\n";
                break;
            }

            int number = readInteger("Enter train number: ");
            string name = readText("Enter train name: ");
            string route = readText("Enter route: ");
            string scheduledTime = readText("Enter scheduled time: ");

            if (type == 1) {
                manager.addTrain(make_unique<PassengerTrain>(
                    number, name, route, scheduledTime));
            } else {
                manager.addTrain(make_unique<FreightTrain>(
                    number, name, route, scheduledTime));
            }
            cout << "Train added and schedule saved.\n";
            break;
        }
        case 2:
            manager.displayAllTrains();
            break;
        case 3: {
            int blockDuration = readInteger("Enter maintenance block duration (minutes): ");
            if (blockDuration < 0) {
                cout << "Block duration cannot be negative.\n";
                break;
            }
            manager.applyMaintenanceBlock(blockDuration);
            cout << "Maintenance block applied and schedule saved.\n";
            break;
        }
        case 4:
            manager.saveSchedules();
            cout << "Schedules saved. Goodbye.\n";
            return 0;
        default:
            cout << "Invalid choice. Please select 1 to 4.\n";
        }
    }
}