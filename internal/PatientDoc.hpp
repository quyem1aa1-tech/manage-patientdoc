#pragma once

#include <string>

namespace clinic {

// NOLINTBEGIN(misc-non-private-member-variables-in-classes)
struct Patient {
    std::string id;
    std::string name;
    int age = 0;
    std::string diagnosis;
    std::string note;

    Patient() = default;

    Patient(std::string in_id, std::string in_name, int in_age, std::string in_diagnosis,
            std::string in_note)
        : id(std::move(in_id)), name(std::move(in_name)), age(in_age),
          diagnosis(std::move(in_diagnosis)), note(std::move(in_note)) {};

    ~Patient() = default;

    // avoid copy constructor
    Patient(const Patient&) = delete;
    auto operator=(const Patient&) -> Patient& = delete;

    Patient(Patient&&) noexcept = default;
    auto operator=(Patient&&) noexcept -> Patient& = default;
};
// NOLINTEND(misc-non-private-member-variables-in-classes)

} // namespace clinic