// gTest tests for the Medicine Storage Temperature Monitor.
// The C headers have extern "C" guards, so they can be included directly.
#include <gtest/gtest.h>
#include <cstdio>
#include <string>

extern "C" {
#include "medicine.h"
#include "storage.h"
#include "report.h"
}

// A fridge-vaccine style medicine: 2..8 C, 30 min allowed, expires 2027-06-30.
static Medicine make_med(void)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "Vaccine_A", 2.0f, 8.0f, 30, 20270630L);
    return list[0];
}

static const long TODAY = 20261219L;

/* ---------------- date_is_valid ---------------- */
TEST(DateTest, AcceptsNormalDate) { EXPECT_EQ(1, date_is_valid(20261219L)); }
TEST(DateTest, RejectsMonth13)    { EXPECT_EQ(0, date_is_valid(20261319L)); }
TEST(DateTest, RejectsDayZero)    { EXPECT_EQ(0, date_is_valid(20261200L)); }
TEST(DateTest, RejectsOldYear)    { EXPECT_EQ(0, date_is_valid(19991219L)); }

/* ---------------- med_add ---------------- */
TEST(AddTest, AddsValidMedicine)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    EXPECT_EQ(0, med_add(list, &count, "Insulin", 2.0f, 8.0f, 15, 20270301L));
    EXPECT_EQ(1, count);
    EXPECT_EQ(STATUS_SAFE, list[0].status);
    EXPECT_EQ(-1, list[0].excursion_start);
}
TEST(AddTest, RejectsMinNotBelowMax)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    EXPECT_EQ(-2, med_add(list, &count, "X", 8.0f, 2.0f, 30, 20270630L));
    EXPECT_EQ(-2, med_add(list, &count, "X", 5.0f, 5.0f, 30, 20270630L));
    EXPECT_EQ(0, count);
}
TEST(AddTest, RejectsNegativeExcursionTime)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    EXPECT_EQ(-2, med_add(list, &count, "X", 2.0f, 8.0f, -1, 20270630L));
}
TEST(AddTest, RejectsBadDate)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    EXPECT_EQ(-2, med_add(list, &count, "X", 2.0f, 8.0f, 30, 20271399L));
}
TEST(AddTest, RejectsDuplicateName)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "X", 2.0f, 8.0f, 30, 20270630L);
    EXPECT_EQ(-3, med_add(list, &count, "X", 2.0f, 8.0f, 30, 20270630L));
    EXPECT_EQ(1, count);
}
TEST(AddTest, RejectsWhenListFull)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    for (int i = 0; i < MAX_MEDICINES; i++) {
        std::string name = "M" + std::to_string(i);
        ASSERT_EQ(0, med_add(list, &count, name.c_str(), 2.0f, 8.0f, 30, 20270630L));
    }
    EXPECT_EQ(-1, med_add(list, &count, "Extra", 2.0f, 8.0f, 30, 20270630L));
}

/* ---------------- med_update: the decision logic ---------------- */
TEST(UpdateTest, InRangeIsSafe)
{
    Medicine m = make_med();
    med_update(&m, 5.0f, 0, TODAY);
    EXPECT_EQ(STATUS_SAFE, m.status);
}
TEST(UpdateTest, ExactLimitsAreInRange)
{
    Medicine m = make_med();
    med_update(&m, 2.0f, 0, TODAY);
    EXPECT_EQ(STATUS_SAFE, m.status);
    med_update(&m, 8.0f, 5, TODAY);
    EXPECT_EQ(STATUS_SAFE, m.status);
}
TEST(UpdateTest, JustAboveRangeIsWarning)
{
    Medicine m = make_med();
    med_update(&m, 8.1f, 0, TODAY);
    EXPECT_EQ(STATUS_WARNING, m.status);
    EXPECT_EQ(0, m.excursion_start);
}
TEST(UpdateTest, BelowRangeIsWarning)
{
    Medicine m = make_med();
    med_update(&m, 1.5f, 0, TODAY);
    EXPECT_EQ(STATUS_WARNING, m.status);
}
TEST(UpdateTest, ExactlyAtTimeLimitIsStillWarning)
{
    Medicine m = make_med();             // limit = 30 min
    med_update(&m, 9.0f, 0, TODAY);
    med_update(&m, 9.0f, 30, TODAY);     // 30 min out: allowed
    EXPECT_EQ(STATUS_WARNING, m.status);
}
TEST(UpdateTest, OneMinutePastLimitIsUnsafe)
{
    Medicine m = make_med();
    med_update(&m, 9.0f, 0, TODAY);
    med_update(&m, 9.0f, 31, TODAY);     // 31 min out: compromised
    EXPECT_EQ(STATUS_UNSAFE, m.status);
}
TEST(UpdateTest, ShortExcursionThenRecoveryIsSafe)
{
    Medicine m = make_med();
    med_update(&m, 9.0f, 0, TODAY);
    med_update(&m, 5.0f, 10, TODAY);     // back in range after 10 min
    EXPECT_EQ(STATUS_SAFE, m.status);
    EXPECT_EQ(-1, m.excursion_start);
}
TEST(UpdateTest, LongExcursionThenRecoveryIsUnsafe)
{
    Medicine m = make_med();
    med_update(&m, 9.0f, 0, TODAY);
    med_update(&m, 5.0f, 60, TODAY);     // recovered, but was out > 30 min
    EXPECT_EQ(STATUS_UNSAFE, m.status);
}
TEST(UpdateTest, UnsafeStaysUnsafe)
{
    Medicine m = make_med();
    med_update(&m, 9.0f, 0, TODAY);
    med_update(&m, 9.0f, 40, TODAY);
    ASSERT_EQ(STATUS_UNSAFE, m.status);
    med_update(&m, 5.0f, 50, TODAY);
    EXPECT_EQ(STATUS_UNSAFE, m.status);
}
TEST(UpdateTest, ExpiredBeatsEverything)
{
    Medicine m = make_med();
    med_update(&m, 5.0f, 0, 20270701L);  // one day after expiry
    EXPECT_EQ(STATUS_EXPIRED, m.status);
}
TEST(UpdateTest, ExpiryDayItselfIsNotExpired)
{
    Medicine m = make_med();
    med_update(&m, 5.0f, 0, 20270630L);
    EXPECT_EQ(STATUS_SAFE, m.status);
}
TEST(UpdateTest, ZeroAllowedTimeMeansFirstBadReadingStaysWarningUntilNext)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "Strict", 2.0f, 8.0f, 0, 20270630L);
    med_update(&list[0], 9.0f, 0, TODAY);
    EXPECT_EQ(STATUS_WARNING, list[0].status);
    med_update(&list[0], 9.0f, 1, TODAY);
    EXPECT_EQ(STATUS_UNSAFE, list[0].status);
}

/* ---------------- find / edit / delete ---------------- */
TEST(FindTest, FindsExistingAndMissing)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "A", 2.0f, 8.0f, 30, 20270630L);
    med_add(list, &count, "B", 2.0f, 8.0f, 30, 20270630L);
    EXPECT_EQ(1, med_find(list, count, "B"));
    EXPECT_EQ(-1, med_find(list, count, "Z"));
}
TEST(DeleteTest, RemovesMiddleItemAndKeepsOrder)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "A", 2.0f, 8.0f, 30, 20270630L);
    med_add(list, &count, "B", 2.0f, 8.0f, 30, 20270630L);
    med_add(list, &count, "C", 2.0f, 8.0f, 30, 20270630L);
    EXPECT_EQ(0, med_delete(list, &count, "B"));
    EXPECT_EQ(2, count);
    EXPECT_STREQ("A", list[0].name);
    EXPECT_STREQ("C", list[1].name);
    EXPECT_EQ(-1, med_delete(list, &count, "B"));
}
TEST(EditTest, ChangesValues)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "A", 2.0f, 8.0f, 30, 20270630L);
    EXPECT_EQ(0, med_edit(list, count, "A", 15.0f, 25.0f, 60, 20280101L));
    EXPECT_FLOAT_EQ(15.0f, list[0].min_temp);
    EXPECT_FLOAT_EQ(25.0f, list[0].max_temp);
    EXPECT_EQ(60, list[0].max_excursion_min);
    EXPECT_EQ(20280101L, list[0].expiry_date);
}
TEST(EditTest, RejectsBadDataAndUnknownName)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "A", 2.0f, 8.0f, 30, 20270630L);
    EXPECT_EQ(-2, med_edit(list, count, "A", 9.0f, 3.0f, 30, 20270630L));
    EXPECT_EQ(-1, med_edit(list, count, "Z", 2.0f, 8.0f, 30, 20270630L));
    EXPECT_FLOAT_EQ(2.0f, list[0].min_temp);   // unchanged
}
TEST(EditTest, CompromisedStaysCompromised)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "A", 2.0f, 8.0f, 30, 20270630L);
    list[0].status = STATUS_UNSAFE;
    med_edit(list, count, "A", 0.0f, 20.0f, 30, 20270630L);
    EXPECT_EQ(STATUS_UNSAFE, list[0].status);
}

/* ---------------- sort / filter ---------------- */
TEST(SortTest, SortsByExpirySoonestFirst)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "Late",  2.0f, 8.0f, 30, 20280101L);
    med_add(list, &count, "Early", 2.0f, 8.0f, 30, 20270101L);
    med_add(list, &count, "Mid",   2.0f, 8.0f, 30, 20270601L);
    med_sort_by_expiry(list, count);
    EXPECT_STREQ("Early", list[0].name);
    EXPECT_STREQ("Mid",   list[1].name);
    EXPECT_STREQ("Late",  list[2].name);
}
TEST(SortTest, HandlesEmptyAndSingle)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_sort_by_expiry(list, count);
    med_add(list, &count, "One", 2.0f, 8.0f, 30, 20270630L);
    med_sort_by_expiry(list, count);
    EXPECT_STREQ("One", list[0].name);
}
TEST(FilterTest, ReturnsOnlyMatchingStatus)
{
    Medicine list[MAX_MEDICINES];
    int idx[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "A", 2.0f, 8.0f, 30, 20270630L);
    med_add(list, &count, "B", 2.0f, 8.0f, 30, 20270630L);
    med_add(list, &count, "C", 2.0f, 8.0f, 30, 20270630L);
    list[1].status = STATUS_UNSAFE;
    EXPECT_EQ(1, med_filter_by_status(list, count, STATUS_UNSAFE, idx));
    EXPECT_EQ(1, idx[0]);
    EXPECT_EQ(2, med_filter_by_status(list, count, STATUS_SAFE, idx));
    EXPECT_EQ(0, med_filter_by_status(list, count, STATUS_EXPIRED, idx));
}

/* ---------------- status_name ---------------- */
TEST(NameTest, StatusNames)
{
    EXPECT_STREQ("SAFE",    status_name(STATUS_SAFE));
    EXPECT_STREQ("WARNING", status_name(STATUS_WARNING));
    EXPECT_STREQ("UNSAFE",  status_name(STATUS_UNSAFE));
    EXPECT_STREQ("EXPIRED", status_name(STATUS_EXPIRED));
}

/* ---------------- storage: save then load ---------------- */
TEST(StorageTest, RoundTripKeepsAllFields)
{
    const char *path = "test_roundtrip.tmp";
    Medicine a[MAX_MEDICINES], b[MAX_MEDICINES];
    int count = 0;
    med_add(a, &count, "Vaccine_A", 2.0f, 8.0f, 30, 20270630L);
    med_add(a, &count, "Insulin",   2.0f, 8.0f, 15, 20270301L);
    med_update(&a[0], 9.0f, 5, TODAY);           // WARNING, excursion_start = 5
    a[1].status = STATUS_UNSAFE;

    ASSERT_EQ(0, storage_save(path, a, count));
    ASSERT_EQ(2, storage_load(path, b, MAX_MEDICINES));
    EXPECT_STREQ("Vaccine_A", b[0].name);
    EXPECT_FLOAT_EQ(2.0f, b[0].min_temp);
    EXPECT_FLOAT_EQ(8.0f, b[0].max_temp);
    EXPECT_EQ(30, b[0].max_excursion_min);
    EXPECT_EQ(20270630L, b[0].expiry_date);
    EXPECT_EQ(STATUS_WARNING, b[0].status);
    EXPECT_EQ(5, b[0].excursion_start);
    EXPECT_EQ(STATUS_UNSAFE, b[1].status);
    std::remove(path);
}
TEST(StorageTest, MissingFileLoadsZero)
{
    Medicine b[MAX_MEDICINES];
    EXPECT_EQ(0, storage_load("no_such_file.tmp", b, MAX_MEDICINES));
}
TEST(StorageTest, SaveToBadPathFails)
{
    Medicine a[MAX_MEDICINES];
    EXPECT_EQ(-1, storage_save("no_such_dir/x.tmp", a, 0));
}

/* ---------------- report ---------------- */
static std::string capture_report(const Medicine *list, int count)
{
    std::FILE *f = std::tmpfile();
    report_print(f, list, count, TODAY);
    std::rewind(f);
    std::string text;
    char buf[256];
    while (std::fgets(buf, sizeof buf, f) != NULL) text += buf;
    std::fclose(f);
    return text;
}
TEST(ReportTest, CountsAndListsProblemMedicines)
{
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "Good",  2.0f, 8.0f, 30, 20270630L);
    med_add(list, &count, "Bad",   2.0f, 8.0f, 30, 20270630L);
    med_add(list, &count, "Old",   2.0f, 8.0f, 30, 20261201L);
    list[1].status = STATUS_UNSAFE;
    med_check_all_expiry(list, count, TODAY);

    std::string r = capture_report(list, count);
    EXPECT_NE(std::string::npos, r.find("Total medicines: 3"));
    EXPECT_NE(std::string::npos, r.find("SAFE    : 1"));
    EXPECT_NE(std::string::npos, r.find("UNSAFE  : 1"));
    EXPECT_NE(std::string::npos, r.find("EXPIRED : 1"));
    EXPECT_NE(std::string::npos, r.find("Bad"));
    EXPECT_NE(std::string::npos, r.find("Old"));
    EXPECT_EQ(std::string::npos, r.find("Good"));   // safe ones are not listed
}
TEST(ReportTest, SaveWritesFile)
{
    const char *path = "test_report.tmp";
    Medicine list[MAX_MEDICINES];
    int count = 0;
    med_add(list, &count, "Good", 2.0f, 8.0f, 30, 20270630L);
    ASSERT_EQ(0, report_save(path, list, count, TODAY));
    std::FILE *f = std::fopen(path, "r");
    ASSERT_NE(nullptr, f);
    std::fclose(f);
    std::remove(path);
    EXPECT_EQ(-1, report_save("no_such_dir/r.tmp", list, count, TODAY));
}
