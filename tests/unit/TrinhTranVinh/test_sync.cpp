#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "SyncStorage.hpp"
#include "PatientDoc.hpp" // Adjust header name if different

using Clock = std::chrono::steady_clock;

static auto toMs(Clock::duration d) -> double {
    return std::chrono::duration<double, std::milli>(d).count();
}

static auto loadPatients(const std::string& path) -> std::vector<clinic::Patient> {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }

    std::vector<clinic::Patient> patients;
    patients.reserve(100000);

    std::string line;
    // Uncomment if your file has a header row:
    // std::getline(in, line);

    while (std::getline(in, line)) {
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string id, name, ageStr, diagnosis, notes;

        std::getline(ss, id, '\t');
        std::getline(ss, name, '\t');
        std::getline(ss, ageStr, '\t');
        std::getline(ss, diagnosis, '\t');
        std::getline(ss, notes, '\t');

        if (id.empty() || ageStr.empty()) continue;

        auto p = clinic::createPatient(id, name, std::stoi(ageStr), diagnosis, notes);
        if (!p) continue;
        patients.push_back(std::move(p.value()));
    }

    return patients;
}

int main(int argc, char* argv[]) {
    const std::string path = (argc > 1) ? argv[1] : "tests/data/patients_100k_highvocab.txt";

    std::cout << "Loading " << path << "...\n";
    auto tLoadStart = Clock::now();
    std::vector<clinic::Patient> patients = loadPatients(path);
    auto tLoadEnd = Clock::now();

    std::cout << "Loaded " << patients.size() << " patients in "
              << std::fixed << std::setprecision(2)
              << toMs(tLoadEnd - tLoadStart) << " ms\n\n";

    module::SyncStorage storage;

    auto tAddStart = Clock::now();
    std::size_t added = 0;
    for (const auto& p : patients) {
        if (storage.addDoc(p)) {
            ++added;
        }
    }
    auto tAddEnd = Clock::now();

    double totalAddMs = toMs(tAddEnd - tAddStart);
    std::cout << "=== SyncStorage Write-Path Benchmark ===\n";
    std::cout << "Added records : " << added << " / " << patients.size() << "\n";
    std::cout << "Total addDoc  : " << totalAddMs << " ms\n";
    if (added > 0) {
        std::cout << "Avg / patient : " << (totalAddMs * 1000.0 / static_cast<double>(added)) << " us\n";
    }

    // 3 distinct timing measurements for the write path
    double indexMs  = static_cast<double>(g_index_ns) / 1e6;
    double tokensMs = static_cast<double>(g_get_tokens_ns) / 1e6;
    double trieMs   = static_cast<double>(g_trie_ns) / 1e6;
    double sumMs    = indexMs + tokensMs + trieMs;

    std::cout << "\n=== Write-Path 3-Way Split ===\n";
    if (sumMs > 0.0) {
        std::cout << "InvertedIndex::addDoc : " << indexMs  << " ms (" << (indexMs  / sumMs * 100.0) << "%)\n";
        std::cout << "getTokens (copy)      : " << tokensMs << " ms (" << (tokensMs / sumMs * 100.0) << "%)\n";
        std::cout << "TermTrie::insert      : " << trieMs   << " ms (" << (trieMs   / sumMs * 100.0) << "%)\n";
    }
    if (added > 0) {
        std::cout << "Avg / patient         : "
                << (totalAddMs * 1000.0 / static_cast<double>(added)) << " us\n";
    }

    return 0;
}