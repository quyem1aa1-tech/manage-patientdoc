#include <fstream>
#include <iostream>
#include <string>

struct Student {
    std::string name;
    int age{0};
    std::string id;
    std::string address;
};

auto main(int argc, char* argv[]) -> int {
    std::string filepath = "tests/data/sample.txt";

    if (argc > 1) {
        filepath = argv[1];
    }

    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open " << filepath << '\n';
        return 1;
    }

    std::cout << "Reading from: " << filepath << '\n';

    int count = 0;
    if (!(file >> count)) {
        std::cerr << "Error: Failed to read record count from file\n";
        return 1;
    }

    std::cout << "Total records to read: " << count << '\n';

    for (int i = 0; i < count; ++i) {
        Student student;
        if (file >> student.name >> student.age >> student.id >> student.address) {
            std::cout << " -> Loaded [" << student.id << "] " << student.name << " (" << student.age
                      << " yo), " << student.address << '\n';
        } else {
            std::cerr << "Warning: Corrupted record at index " << i << '\n';
            break;
        }
    }
}