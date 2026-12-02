#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace clinic {

enum class PatientError : std::uint8_t { None, InvalidId, InvalidName, InvalidAge };

// NOLINTBEGIN(misc-non-private-member-variables-in-classes)
struct Patient {
    std::string id;
    std::string name;
    int age = 0;
    std::string diagnosis;
    std::string note;

    // avvid constructor copy
    ~Patient() = default;
    Patient(const Patient&) = delete;
    auto operator=(const Patient&) -> Patient& = delete;
    Patient(Patient&&) noexcept = default;
    auto operator=(Patient&&) noexcept -> Patient& = default;

private:
    // Only public createPatient
    friend auto createPatient(std::string_view in_id, std::string_view in_name, int in_age,
                              std::string_view in_diagnosis, std::string_view in_note,
                              PatientError* out_err) -> std::optional<Patient>;

    Patient(std::string in_id, std::string in_name, int in_age, std::string in_diagnosis,
            std::string in_note)
        : id(std::move(in_id)), name(std::move(in_name)), age(in_age),
          diagnosis(std::move(in_diagnosis)), note(std::move(in_note)) {}
};

[[nodiscard]] auto createPatient(std::string_view in_id, std::string_view in_name, int in_age,
                                 std::string_view in_diagnosis, std::string_view in_note,
                                 PatientError* out_err = nullptr) -> std::optional<Patient>;

[[nodiscard]] auto isValidPatientId(std::string_view in_id) noexcept -> bool;
[[nodiscard]] auto isValidName(std::string_view in_name) noexcept -> bool;
[[nodiscard]] auto isValidAge(int in_age) noexcept -> bool;
// NOLINTEND(misc-non-private-member-variables-in-classes)

} // namespace clinic