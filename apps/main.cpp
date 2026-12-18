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

constexpr int kTotalRecords = 100000;
constexpr int kGarbageEveryN = 10; // 10% (1 trên 10 dòng = 10,000 dòng rác)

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

void generate100kWith10PctGarbage(const fs::path& data_file, int count = kTotalRecords) {
    if (data_file.has_parent_path()) {
        fs::create_directories(data_file.parent_path());
    }
    std::ofstream ofs(data_file, std::ios::out | std::ios::trunc);

    for (int i = 1; i <= count; ++i) {
        const int year = 2020 + (i % 7);
        std::ostringstream id_ss;
        id_ss << "IUP-" << std::setw(6) << std::setfill('0') << i
              << "-" << std::setw(4) << std::setfill('0') << year;

        if (i % kGarbageEveryN == 0) {
            // 10% dữ liệu rác: sai định dạng ID / tên có số / tuổi ngoài [0..149]
            const int mode = (i / kGarbageEveryN) % 3;
            if (mode == 0) {
                ofs << "INVALID-" << i << "\tNguyen Van 99\t250\tgarbage diag\tgarbage note\n";
            } else if (mode == 1) {
                ofs << id_ss.str() << "\tTran Thi 123\t-5\tunknown diag\tinvalid age\n";
            } else {
                ofs << "BADID-" << i << "\tLe Minh @#\t999\tcorrupt record\tcheck log\n";
            }
        } else {
            const std::string full_name = std::string(kFirstNames[i % 10]) + " " +
                                          kMiddleNames[(i / 10) % 10] + " " +
                                          kLastNames[(i / 100) % 10];
            const int age = 18 + (i % 65);
            const std::string diag = kDiagnoses[i % 8];
            const std::string note = kNotes[i % 6];

            ofs << id_ss.str() << "\t" << full_name << "\t" << age
                << "\t" << diag << "\t" << note << "\n";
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
                                 : (repo_root / "data" / "patients.txt");
    const fs::path py_script = repo_root / "scripts" / "test_cli.py";

    if (!fs::exists(py_script)) {
        std::cerr << "[ERROR] Script not found: " << py_script.string() << "\n";
        return 1;
    }

    if (!fs::exists(data_file)) {
        std::cout << "[APP] Generating " << kTotalRecords
                  << " records (10% garbage) at: " << data_file.string() << "\n";
        generate100kWith10PctGarbage(data_file, kTotalRecords);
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
/*
# 1. Vào thư mục gốc dự án và xóa file data cũ (nếu có) để sinh lại đúng 100k dòng có 10% rác
cd ~/manage-patientdoc
rm -f data/patients_100k.txt

# 2. Cấu hình CMake (bật PIC) và build các thư viện tĩnh + target patient_app
cmake -S . -B build -G Ninja -DCMAKE_POSITION_INDEPENDENT_CODE=ON
cmake --build build

# 3. Biên dịch thư viện động cầu nối scripts/libpatient_bridge.so
LIB_CHUNG=$(find build -name "libmod_chungchitam.a" | head -n 1)
LIB_VINH=$(find build -name "libmod_trinhtranvinh.a" | head -n 1)
LIB_TRUONG=$(find build -name "libmod_truongthevinh.a" | head -n 1)

g++ -std=c++20 -fPIC -shared scripts/bridge_cli.cpp \
  -Iinclude \
  -Iinternal \
  -Imodules/ChungChiTam \
  -Imodules/TrinhTranVinh \
  -Imodules/TruongTheVinh \
  -Wl,--whole-archive \
    "$LIB_CHUNG" \
    "$LIB_VINH" \
    "$LIB_TRUONG" \
  -Wl,--no-whole-archive \
  -o scripts/libpatient_bridge.so

# 4. Chạy app điều phối (tự sinh data/patients_100k.txt và gọi scripts/test_cli.py)
./build/patient_app
*/