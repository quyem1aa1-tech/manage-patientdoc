#include <InvertedIndex.hpp>
#include <PatientDoc.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

using namespace std;
using namespace clinic;
using namespace indexing;

// make update && ctest --test-dir build/debug --output-on-failure

class InvertedIndexTest : public ::testing::Test {
protected:
    InvertedIndex index;
};

TEST_F(InvertedIndexTest, CreateIndex) {

    EXPECT_EQ(index.size(), 0);
    EXPECT_TRUE(index.getAllIds().empty());
    EXPECT_FALSE(index.contains("IUP-000001-2026"));
}

TEST_F(InvertedIndexTest, InsertData) {

    constexpr int Age_Patient = 25;
    auto firstpatient =
        createPatient("IUP-000001-2026", "Nguyen Van Minh", Age_Patient, "Flu", "Note");

    EXPECT_TRUE(index.addDoc(*firstpatient));
    EXPECT_EQ(index.size(), 1);
    EXPECT_TRUE(index.contains("IUP-000001-2026"));
}

TEST_F(InvertedIndexTest, RejectsDuplicateId) {

    constexpr int Age_Patient = 30;
    auto originalDoc =
        createPatient("IUP-000001-2026", "Nguyen Van A", Age_Patient, "Cold", "Note 1");
    ASSERT_TRUE(originalDoc);
    ASSERT_TRUE(index.addDoc(*originalDoc));

    constexpr int kPatientAge = 25;
    auto duplicateDoc =
        createPatient("IUP-000001-2026", "Truong The Vinh", kPatientAge, "Flu", "Note 2");
    ASSERT_TRUE(duplicateDoc);

    EXPECT_FALSE(index.addDoc(*duplicateDoc));
    EXPECT_EQ(index.size(), 1);
    EXPECT_TRUE(index.search(SearchField::Name, "Truong The Vinh").empty());
    EXPECT_FALSE(index.search(SearchField::Name, "Nguyen Van A").empty());
}
// TEST LIST ID BY NAME
TEST_F(InvertedIndexTest, SearchByNameCaseInsensitive) {
    constexpr int kPatientAge = 25;
    constexpr int anotherPatientAge = 30;
    auto firstPatient =
        createPatient("IUP-000001-2026", "Nguyen Van Minh", kPatientAge, "Flu", "Note");
    auto sameNamePatient = createPatient("IUP-000002-2026", "Minh", kPatientAge, "Flu", "Note");
    auto secondPatient =
        createPatient("IUP-000003-2026", "Nguyen Minh", anotherPatientAge, "Flu", "Note 2");

    ASSERT_TRUE(index.addDoc(*firstPatient));
    ASSERT_TRUE(index.addDoc(*sameNamePatient));
    ASSERT_TRUE(index.addDoc(*secondPatient));

    auto listIds = index.search(SearchField::Name, "MINH");

    vector<string> expected0 = {"IUP-000001-2026", "IUP-000002-2026", "IUP-000003-2026"};
    EXPECT_EQ(listIds, expected0);

    auto onlyName = index.search(SearchField::Name, "Nguyen Minh");
    std::vector<string> expected1 = {"IUP-000001-2026", "IUP-000003-2026"};
    EXPECT_EQ(onlyName, expected1);

    auto listAges = index.search(SearchField::Age, "25");
    vector<string> expected2 = {"IUP-000001-2026", "IUP-000002-2026"};
    EXPECT_EQ(listAges, expected2);

    auto res = index.search(SearchField::Name, "flu");
    EXPECT_TRUE(res.empty());
}

TEST_F(InvertedIndexTest, SearchAll) {
    constexpr int kPatientAge = 25;
    constexpr int anotherPatientAge = 30;
    auto firstPatient =
        createPatient("IUP-000001-2026", "Nguyen Van Minh", kPatientAge, "Flu", "Minh");
    auto sameNamePatient = createPatient("IUP-000002-2026", "Minh", kPatientAge, "Flu", "Note");
    auto secondPatient =
        createPatient("IUP-000003-2026", "Nguyen Minh", anotherPatientAge, "Flu", "Note 2");

    ASSERT_TRUE(index.addDoc(*firstPatient));
    ASSERT_TRUE(index.addDoc(*sameNamePatient));
    ASSERT_TRUE(index.addDoc(*secondPatient));

    auto listAll = index.search(SearchField::All, "Minh 25 Flu");

    vector<string> expected0 = {"IUP-000001-2026", "IUP-000002-2026"};
    EXPECT_EQ(listAll, expected0);

    auto listAllName = index.search(SearchField::All, "Minh");
    vector<string> expected1 = {"IUP-000001-2026", "IUP-000002-2026", "IUP-000003-2026"};

    EXPECT_EQ(listAllName, expected1);
}
// make update && ctest --test-dir build/debug --output-on-failure