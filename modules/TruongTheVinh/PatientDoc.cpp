#include <PatientDoc.hpp>
#include <cctype>
#include <optional>

namespace clinic {

[[nodiscard]] auto createPatient(std::string_view in_id, std::string_view in_name, int in_age,
                                 std::string_view in_diagnosis, std::string_view in_note,
                                 PatientError* out_err) -> std::optional<Patient> {

    if (!isValidPatientId(in_id)) {
        if (out_err != nullptr) {
            *out_err = PatientError::InvalidId;
        }
        return std::nullopt;
    }
    if (!isValidName(in_name)) {
        if (out_err != nullptr) {
            *out_err = PatientError::InvalidName;
        }
        return std::nullopt;
    }
    if (!isValidAge(in_age)) {
        if (out_err != nullptr) {
            *out_err = PatientError::InvalidAge;
        }
        return std::nullopt;
    }
    if (out_err != nullptr) {
        *out_err = PatientError::None;
    }

    return Patient{std::string{in_id}, std::string{in_name}, in_age, std::string{in_diagnosis},
                   std::string{in_note}};
}

[[nodiscard]] auto isValidName(std::string_view in_name) noexcept -> bool {
    bool hasLetter = false;

    for (const char word : in_name) {
        const auto unsignedword = static_cast<unsigned char>(word);

        if (std::isalpha(unsignedword) != 0) {
            hasLetter = true;
        } else if (word == ' ') {
            continue;
        } else {
            return false; // Forbidden "???", "!!!", "////", number 0-9,...
        }
    }

    return hasLetter;
}

[[nodiscard]] auto isValidAge(int in_age) noexcept -> bool {
    constexpr int MAXAGE = 150;
    constexpr int MINAGE = 0;

    return in_age >= MINAGE && in_age < MAXAGE;
}

[[nodiscard]] auto isValidPatientId(std::string_view in_id) noexcept -> bool {

    constexpr std::string_view PREFIX = "IUP-";
    constexpr std::size_t SECOND_DASH_POS = 10;
    constexpr std::size_t LEN_ID = 15;

    if (in_id.size() != LEN_ID) {
        return false;
    }

    if (in_id.substr(0, PREFIX.size()) != PREFIX || in_id[SECOND_DASH_POS] != '-') {
        return false;
    }

    for (std::size_t i = 4; i < LEN_ID; ++i) {
        if (i == SECOND_DASH_POS) {
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(in_id[i])) == 0) {
            return false;
        }
    }

    return !in_id.empty();
}
} // namespace clinic