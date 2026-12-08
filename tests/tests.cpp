// Unit tests for the date math, fiscal calendar, week numbers and the go-to parsers.
// Includes the app source directly so the static functions are reachable; wWinMain goes unused.
// Build and run with test.cmd.

#include "../src/calendar.cpp"
#include <cstdio>

static int g_failures = 0, g_checks = 0;

#define CHECK(cond) do { g_checks++; if (!(cond)) { g_failures++; \
    std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

// Like CHECK, with a wide-string context (the input that was tested).
#define CHECK_IN(cond, input) do { g_checks++; if (!(cond)) { g_failures++; \
    std::printf("FAIL %s:%d: %s  [input: \"%ls\"]\n", __FILE__, __LINE__, #cond, std::wstring(input).c_str()); } } while (0)

static int Z(int y, int m, int d) { return DaysFromCivil(y, m, d); }

// ---------------------------------------------------------------------------
static void TestDayNumbers() {
    CHECK(Z(1970, 1, 1) == 0);
    CHECK(DayOfWeek(Z(1970, 1, 1)) == 4);  // Thursday
    CHECK(DayOfWeek(Z(2000, 1, 1)) == 6);  // Saturday
    CHECK(DayOfWeek(Z(2026, 12, 8)) == 2); // Tuesday
    CHECK(DayOfWeek(Z(1, 1, 1)) == 1);     // Monday (proleptic Gregorian)

    // Every day from 0001-01-01 to 9999-12-31: consecutive numbers that convert back to the same date.
    int expected = Z(1, 1, 1), bad = 0;
    for (int y = 1; y <= 9999; y++)
        for (int m = 1; m <= 12; m++)
            for (int d = 1; d <= DaysInMonth(y, m); d++, expected++) {
                int z = Z(y, m, d), yy, mm, dd;
                CivilFromDays(z, yy, mm, dd);
                if (z != expected || yy != y || mm != m || dd != d) bad++;
            }
    CHECK(bad == 0);
    CHECK(expected - Z(1, 1, 1) == 3652059); // days in 0001..9999

    CHECK(IsLeap(2000) && IsLeap(2024) && !IsLeap(1900) && !IsLeap(2026));
    CHECK(DaysInMonth(2024, 2) == 29 && DaysInMonth(2026, 2) == 28 && DaysInMonth(2026, 12) == 31);
}

// ---------------------------------------------------------------------------
static int WeeksIn(int fy) { return (FiscalYearStart(fy + 1) - FiscalYearStart(fy)) / 7; }

static bool FiscalIs(int z, int year, int week, int period, int quarter) {
    Fiscal f = FiscalOf(z);
    return f.year == year && f.week == week && f.period == period && f.quarter == quarter;
}

static void TestFiscal() {
    // Fiscal year starts (the Monday after the Sunday nearest Jan 31)
    CHECK(FiscalYearStart(2023) == Z(2023, 1, 30));
    CHECK(FiscalYearStart(2024) == Z(2024, 1, 29)); // Jan 31, 2024 is a Wednesday: the earlier Sunday wins
    CHECK(FiscalYearStart(2025) == Z(2025, 2, 3));
    CHECK(FiscalYearStart(2026) == Z(2026, 2, 2));  // README example
    CHECK(FiscalYearStart(2027) == Z(2027, 2, 1));
    for (int fy = 2000; fy <= 2100; fy++) CHECK(DayOfWeek(FiscalYearStart(fy)) == 1); // always a Monday

    // Year lengths
    CHECK(WeeksIn(2023) == 52);
    CHECK(WeeksIn(2024) == 53);
    CHECK(WeeksIn(2025) == 52);
    CHECK(WeeksIn(2026) == 52);
    for (int fy = 1900; fy <= 2200; fy++) CHECK(WeeksIn(fy) == 52 || WeeksIn(fy) == 53);

    // Year boundaries
    CHECK(FiscalIs(Z(2024, 1, 28), 2023, 52, 12, 4)); // last day of FY2023
    CHECK(FiscalIs(Z(2024, 1, 29), 2024, 1, 1, 1));   // first day of FY2024
    CHECK(FiscalIs(Z(2025, 1, 27), 2024, 53, 12, 4)); // week 53 joins P12
    CHECK(FiscalIs(Z(2025, 2, 2), 2024, 53, 12, 4));
    CHECK(FiscalIs(Z(2025, 2, 3), 2025, 1, 1, 1));
    CHECK(FiscalIs(Z(2027, 1, 31), 2026, 52, 12, 4)); // README: FY2026 ends Jan 31, 2027
    CHECK(FiscalIs(Z(2026, 1, 1), 2025, 48, 12, 4));  // calendar year and fiscal year differ in January

    // Today in the screenshots: Tue Dec 8, 2026 is FW45, P11, Q4
    CHECK(FiscalIs(Z(2026, 12, 8), 2026, 45, 11, 4));
    CHECK(FiscalLabel(2026, 12) == L"FY26 · Q4 · P11");

    // 4-4-5 period boundaries: last week of each period, then the first week of the next
    static const int lastWeek[12] = {4, 8, 13, 17, 21, 26, 30, 34, 39, 43, 47, 52};
    int start = FiscalYearStart(2026);
    for (int p = 1; p <= 12; p++) {
        int w = lastWeek[p - 1];
        CHECK(FiscalOf(start + (w - 1) * 7 + 6).period == p); // the Sunday ending that week
        CHECK(FiscalOf(start + (w - 1) * 7).quarter == (p - 1) / 3 + 1);
        if (p < 12) CHECK(FiscalOf(start + w * 7).period == p + 1);
    }
}

// ---------------------------------------------------------------------------
static void TestWeekNumbers() {
    g.firstDow = 1; // Monday: ISO 8601, rows start on Monday
    CHECK(WeekNumber(Z(2026, 12, 28)) == 53); // 2026 has 53 ISO weeks
    CHECK(WeekNumber(Z(2027, 1, 4)) == 1);
    CHECK(WeekNumber(Z(2024, 12, 30)) == 1);  // Dec 30, 2024 belongs to 2025-W01
    CHECK(WeekNumber(Z(2020, 12, 28)) == 53);
    CHECK(WeekNumber(Z(2021, 1, 4)) == 1);
    CHECK(WeekNumber(Z(2026, 12, 7)) == 50);
    CHECK(RowFiscalWeek(Z(2026, 12, 7)) == 45);

    g.firstDow = 0; // Sunday: the week containing Jan 1 is week 1
    CHECK(WeekNumber(Z(2025, 12, 28)) == 1);  // contains Jan 1, 2026
    CHECK(WeekNumber(Z(2026, 12, 6)) == 50);  // screenshot: rows 49..2 for Dec 2026
    CHECK(WeekNumber(Z(2026, 12, 20)) == 52);
    CHECK(WeekNumber(Z(2026, 12, 27)) == 1);  // contains Jan 1, 2027
    CHECK(RowFiscalWeek(Z(2026, 12, 6)) == 45); // uses the row's Monday, Dec 7
    CHECK(GridStart(2026, 12) == Z(2026, 11, 29));

    g.firstDow = 1;
    CHECK(GridStart(2026, 12) == Z(2026, 11, 30));
    CHECK(GridStart(2026, 6) == Z(2026, 6, 1)); // month starting on Monday: no leading days
}

// ---------------------------------------------------------------------------
struct DateCase { const wchar_t* in; int y, m, d; };

static void ExpectDates(const DateCase* cases, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int y = -1, m = -1, d = -1;
        bool ok = ParseDate(cases[i].in, y, m, d);
        CHECK_IN(ok && y == cases[i].y && m == cases[i].m && d == cases[i].d, cases[i].in);
    }
}

static void TestParseDate() {
    static const wchar_t* en[] = {L"January", L"February", L"March", L"April", L"May", L"June", L"July",
                                  L"August", L"September", L"October", L"November", L"December"};
    for (int i = 0; i < 12; i++) g.monthNames[i] = en[i];
    g.viewY = 2026; g.viewM = 12;

    g.dateOrder = 0; // M/D/Y
    static const DateCase mdy[] = {
        {L"5/28", 2026, 5, 28},       {L"5/28/2027", 2027, 5, 28}, {L"5/28/27", 2027, 5, 28},
        {L"5/2027", 2027, 5, 0},      {L"2027", 2027, 12, 0},      {L"may", 2026, 5, 0},
        {L"May 28", 2026, 5, 28},     {L"dec 2027", 2027, 12, 0},  {L"28 may 2027", 2027, 5, 28},
        {L"may 28th", 2026, 5, 28},   {L"sept 3", 2026, 9, 3},     {L"5", 2026, 5, 0},
        {L"28", 2026, 12, 28},        {L"2027-05-28", 2027, 5, 28}, {L"  5 / 28  ", 2026, 5, 28},
        {L"2/29/2028", 2028, 2, 29},
    };
    ExpectDates(mdy, std::size(mdy));

    g.dateOrder = 1; // D/M/Y
    static const DateCase dmy[] = {
        {L"28/5", 2026, 5, 28}, {L"28/5/2027", 2027, 5, 28}, {L"3/4", 2026, 4, 3}, {L"5/2027", 2027, 5, 0},
    };
    ExpectDates(dmy, std::size(dmy));

    g.dateOrder = 2; // Y/M/D
    static const DateCase ymd[] = {{L"2027/5/28", 2027, 5, 28}, {L"27/5/28", 2027, 5, 28}};
    ExpectDates(ymd, std::size(ymd));

    g.dateOrder = 0;
    int y, m, d, ty, tm, td;
    CivilFromDays(TodaySerial(), ty, tm, td);
    for (const wchar_t* s : {L"today", L"Today", L"now", L"t"}) {
        bool ok = ParseDate(s, y, m, d);
        CHECK_IN(ok && y == ty && m == tm && d == td, s);
    }

    for (const wchar_t* s : {L"", L"   ", L"2/30", L"2/29/2027", L"13/1", L"0/5", L"foo", L"ma",
                             L"may june", L"5/28/2027/1", L"28x", L"may 2027 28 1", L"10000",
                             L"5/0", L"5/00", L"0", L"may 0", L"0 may 2027", L"5/0/2027"}) { // a typed day of 0
        CHECK_IN(!ParseDate(s, y, m, d), s);
    }
}

static void TestParseFiscalWeek() {
    g.viewY = 2026; g.viewM = 12; // shown fiscal year: FY2026
    struct FwCase { const wchar_t* in; int z; };
    const FwCase ok[] = {
        {L"FW12", Z(2026, 4, 20)},      {L"fw12", Z(2026, 4, 20)},      {L" FW 12", Z(2026, 4, 20)},
        {L"FW1", Z(2026, 2, 2)},        {L"FW52", Z(2027, 1, 25)},      {L"FW12 2027", Z(2027, 4, 19)},
        {L"FW12/27", Z(2027, 4, 19)},   {L"FW12-2027", Z(2027, 4, 19)}, {L"FW53 2024", Z(2025, 1, 27)},
    };
    for (const auto& c : ok) {
        int z = 0;
        bool parsed = ParseFiscalWeek(c.in, z);
        CHECK_IN(parsed && z == c.z, c.in);
    }

    g.viewY = 2026; g.viewM = 1; // mid-January 2026 belongs to FY2025
    { int z = 0; CHECK(ParseFiscalWeek(L"FW1", z) && z == Z(2025, 2, 3)); }

    g.viewY = 2026; g.viewM = 12;
    for (const wchar_t* s : {L"FW53", L"FW0", L"FW", L"FWx", L"FW12 202", L"FW12 2027x", L"W12", L"12"}) {
        int z = 0;
        CHECK_IN(!ParseFiscalWeek(s, z), s);
    }
}

// ---------------------------------------------------------------------------
int main() {
    TestDayNumbers();
    TestFiscal();
    TestWeekNumbers();
    TestParseDate();
    TestParseFiscalWeek();
    if (g_failures) std::printf("%d of %d checks failed\n", g_failures, g_checks);
    else std::printf("All %d checks passed\n", g_checks);
    return g_failures ? 1 : 0;
}
