#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/wait.h>

namespace fs = std::filesystem;

namespace {

constexpr int kValidRecords = 100000;
constexpr int kGarbageRecords = 10000;

constexpr const char* kFirstNames[] = {
    "Nguyen", "Tran", "Le", "Pham", "Hoang", "Huynh", "Phan", "Vu", "Vo", "Dang"
};
constexpr const char* kMiddleNames[] = {
    "Van", "Thi", "Minh", "Hoang", "Quoc", "Thanh", "Duc", "Ngoc", "Gia", "Anh"
};
constexpr const char* kLastNames[] = {
    "Tam", "An", "Binh", "Khoa", "Lan", "Long", "Mai", "Nam", "Phuc", "Vy"
};
constexpr const char* kDiagnoses[] = {
    "viem gan man tinh",
    "tang huyet ap giai doan 1",
    "dai thao duong type 2",
    "viem phe quan cap",
    "roi loan nhip tim",
    "viem da day ta trang",
    "hen phe quan",
    "suy than man"
};
constexpr const char* kNotes[] = {
    "tai kham sau 2 tuan",
    "xet nghiem mau dinh ky",
    "theo doi huyet ap hang ngay",
    "can giam an man va nghi ngoi",
    "cho ket qua sieu am bung",
    "dung thuoc dung lieu chi dinh"
};

auto shellQuote(const std::string& s) -> std::string {
    std::string out = "'";
    for (char ch : s) {
        if (ch == '\'') {
            out += "'\\''";
        } else {
            out.push_back(ch);
        }
    }
    out.push_back('\'');
    return out;
}

void generate110kWithGarbage(const fs::path& data_file,
                              int valid_count = kValidRecords,
                              int garbage_count = kGarbageRecords) {
    if (data_file.has_parent_path()) {
        fs::create_directories(data_file.parent_path());
    }
    std::ofstream ofs(data_file, std::ios::out | std::ios::trunc);

    // 100,000 du lieu chuan
    for (int i = 1; i <= valid_count; ++i) {
        const int year = 2020 + (i % 7);
        std::ostringstream id_ss;
        id_ss << "IUP-" << std::setw(6) << std::setfill('0') << i
              << "-" << std::setw(4) << std::setfill('0') << year;

        const std::string full_name = std::string(kFirstNames[i % 10]) + " " +
                                      kMiddleNames[(i / 10) % 10] + " " +
                                      kLastNames[(i / 100) % 10];
        const int age = 18 + (i % 65);
        const std::string diag = kDiagnoses[i % 8];
        const std::string note = kNotes[i % 6];

        ofs << id_ss.str() << "\t" << full_name << "\t" << age
            << "\t" << diag << "\t" << note << "\n";
    }

    // 10,000 du lieu rac
    for (int j = 1; j <= garbage_count; ++j) {
        const int idx = valid_count + j;
        const int year = 2020 + (idx % 7);
        std::ostringstream id_ss;
        id_ss << "IUP-" << std::setw(6) << std::setfill('0') << idx
              << "-" << std::setw(4) << std::setfill('0') << year;

        const int mode = j % 3;
        if (mode == 0) {
            ofs << "INVALID-" << idx << "\tNguyen Van 99\t250\tgarbage diag\tgarbage note\n";
        } else if (mode == 1) {
            ofs << id_ss.str() << "\tTran Thi 123\t-5\tunknown diag\tinvalid age\n";
        } else {
            ofs << "BADID-" << idx << "\tLe Minh @#\t999\tcorrupt record\tcheck log\n";
        }
    }
}

auto findRepoRoot() -> fs::path {
    fs::path cur = fs::current_path();
    while (true) {
        if (fs::exists(cur / "scripts" / "test_cli.py") && fs::exists(cur / "CMakeLists.txt")) {
            return cur;
        }
        if (!cur.has_parent_path() || cur == cur.parent_path()) {
            break;
        }
        cur = cur.parent_path();
    }
    return fs::current_path();
}

} // namespace

auto main(int argc, char* argv[]) -> int {
    const fs::path repo_root = findRepoRoot();
    const fs::path data_file = (argc >= 2)
                                 ? fs::path(argv[1])
                                 : (repo_root / "data" / "patients_110k.txt");
    const fs::path py_script = repo_root / "scripts" / "test_cli.py";

    if (!fs::exists(py_script)) {
        std::cerr << "[ERROR] Script not found: " << py_script.string() << "\n";
        return 1;
    }

    if (!fs::exists(data_file)) {
        std::cout << "[APP] Generating " << (kValidRecords + kGarbageRecords)
                  << " records (" << kValidRecords << " valid + " << kGarbageRecords
                  << " garbage) at: " << data_file.string() << "\n";
        generate110kWithGarbage(data_file, kValidRecords, kGarbageRecords);
    } else {
        std::cout << "[APP] Using existing data file: " << data_file.string() << "\n";
    }

    const std::string cmd = "PATIENT_DATA_FILE=" + shellQuote(data_file.string()) +
                            " python3 " + shellQuote(py_script.string());

    const int status = std::system(cmd.c_str());
    if (status == -1) {
        std::cerr << "[ERROR] Failed to execute test script.\n";
        return 1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return 1;
}