#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "History.hpp"

namespace fs = std::filesystem;

// ============================================================================
// Формат записи
// ============================================================================

TEST(HistoryFormatTest, FormatNumber) {
    EXPECT_EQ(history::formatNumber(5), "5");
    EXPECT_EQ(history::formatNumber(0.5), "0.5");
    EXPECT_EQ(history::formatNumber(-3.25), "-3.25");
    EXPECT_EQ(history::formatNumber(1e20), "1e+20");
    EXPECT_EQ(history::formatNumber(0.1 + 0.2), "0.3");
}

TEST(HistoryFormatTest, BinaryRecord) {
    EXPECT_EQ(history::formatRecord("+", 2, 9, 16, 25), "9 + 16 = 25");
    EXPECT_EQ(history::formatRecord("-", 2, 3, 5, -2), "3 - 5 = -2");
    EXPECT_EQ(history::formatRecord("^", 2, 2, 10, 1024), "2 ^ 10 = 1024");
    EXPECT_EQ(history::formatRecord("/", 2, 1, 4, 0.25), "1 / 4 = 0.25");
}

TEST(HistoryFormatTest, UnaryRecord) {
    EXPECT_EQ(history::formatRecord("sin", 1, 30, 0, 0.5), "sin(30) = 0.5");
    EXPECT_EQ(history::formatRecord("tg", 1, 45, 0, 1), "tg(45) = 1");
    EXPECT_EQ(history::formatRecord("ctg", 1, -45, 0, -1), "ctg(-45) = -1");
}

TEST(HistoryFormatTest, RootRecord) {
    EXPECT_EQ(history::formatRecord("sqrt", 1, 25, 2, 5), "sqrt(25) = 5");
    EXPECT_EQ(history::formatRecord("sqrt", 1, 27, 3, 3), "sqrt[3](27) = 3");
    EXPECT_EQ(history::formatRecord("sqrt", 1, -8, 3, -2), "sqrt[3](-8) = -2");
}

// ============================================================================
// Разбор записи
// ============================================================================

TEST(HistoryParseTest, ValidRecordsReturnResult) {
    EXPECT_DOUBLE_EQ(*history::parseRecord("9 + 16 = 25"), 25);
    EXPECT_DOUBLE_EQ(*history::parseRecord("3 - 5 = -2"), -2);
    EXPECT_DOUBLE_EQ(*history::parseRecord("-5 - -3 = -2"), -2);
    EXPECT_DOUBLE_EQ(*history::parseRecord("2 ^ -2 = 0.25"), 0.25);
    EXPECT_DOUBLE_EQ(*history::parseRecord("1e+20 * 10 = 1e+21"), 1e21);
    EXPECT_DOUBLE_EQ(*history::parseRecord("sqrt(25) = 5"), 5);
    EXPECT_DOUBLE_EQ(*history::parseRecord("sqrt[3](27) = 3"), 3);
    EXPECT_DOUBLE_EQ(*history::parseRecord("sin(30) = 0.5"), 0.5);
    EXPECT_DOUBLE_EQ(*history::parseRecord("cos(0) = 1"), 1);
    EXPECT_DOUBLE_EQ(*history::parseRecord("tg(-45) = -1"), -1);
    EXPECT_DOUBLE_EQ(*history::parseRecord("ctg(45) = 1"), 1);
}

TEST(HistoryParseTest, InvalidRecordsAreRejected) {
    const std::vector<std::string> bad = {
        "",
        "hello",
        "hello = 5",
        "1 + 2",                // нет результата
        "1 + 2 = ",
        "1 + 2 = x",
        "1 + 2 = 3 extra",
        "= 5",
        " = 5",
        "1 ++ 2 = 3",           // неизвестная операция
        "1 % 2 = 1",
        "1 +2 = 3",             // нет пробела
        "1 + 2 + 3 = 6",        // три операнда
        "foo(3) = 1",           // неизвестная функция
        "sin() = 0",
        "sin(abc) = 0",
        "sin(1 = 0",
        "sin(1)) = 0",
        "sqrt[0](4) = 2",       // степень корня должна быть натуральной
        "sqrt[2.5](4) = 2",
        "sqrt[-3](8) = 2",
        "sqrt[x](4) = 2",
        "1 + 2 = inf",
        "1 + 2 = nan",
        "1 + 2 = 1e999",
        "inf + 2 = 3",
        "0x10 + 1 = 17",
        "1 + 2 = 3\t",
        std::string("1 + 2 = 3\0", 10),
        std::string(300, '1') + " + 1 = 2",  // слишком длинная строка
    };
    for (const auto& line : bad) {
        EXPECT_FALSE(history::parseRecord(line).has_value()) << "line: '" << line << "'";
    }
}

TEST(HistoryParseTest, RoundTripWithFormat) {
    struct Case { const char* symbol; std::size_t operands; double a, b, result; };
    const std::vector<Case> cases = {
        {"+", 2, 1.5, 2.25, 3.75},      {"-", 2, -1e10, 3, -1e10 - 3},
        {"*", 2, 1e150, 1e150, 1e300},  {"/", 2, 1, 3, 1.0 / 3.0},
        {"^", 2, 2, 0.5, 1.4142135623},  {"sqrt", 1, 27, 3, 3},
        {"sqrt", 1, 2, 2, 1.4142135623}, {"sin", 1, 1e-9, 0, 1e-9},
        {"cos", 1, 30, 0, 0.866025403784}, {"tg", 1, 45, 0, 1},
        {"ctg", 1, 1e5, 0, -0.0123456789},
    };
    for (const auto& c : cases) {
        const std::string record = history::formatRecord(c.symbol, c.operands, c.a, c.b, c.result);
        const auto parsed = history::parseRecord(record);
        ASSERT_TRUE(parsed.has_value()) << record;
        EXPECT_NEAR(*parsed, c.result, std::abs(c.result) * 1e-11) << record;
    }
}

// ============================================================================
// Файл: сохранение и загрузка
// ============================================================================

class HistoryFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
        dir = fs::temp_directory_path() / (std::string("calc_history_") + info->test_suite_name() + "_" + info->name());
        fs::remove_all(dir);
        fs::create_directories(dir);
    }
    void TearDown() override {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }

    std::string pathOf(const std::string& name) const { return (dir / name).string(); }

    void writeRaw(const std::string& name, const std::string& content) const {
        std::ofstream out(dir / name, std::ios::binary);
        out << content;
    }

    fs::path dir;
};

TEST_F(HistoryFileTest, SaveThenLoadRoundTrip) {
    const std::vector<std::string> records = { "9 + 16 = 25", "sqrt(25) = 5", "sqrt[3](27) = 3", "sin(30) = 0.5" };
    const std::string path = pathOf("history.txt");

    history::save(path, records);
    const history::LoadResult loaded = history::load(path);

    EXPECT_EQ(loaded.records, records);
    EXPECT_EQ(loaded.skipped, 0u);
    EXPECT_FALSE(loaded.truncated);
}

TEST_F(HistoryFileTest, SavedFileIsPlainText) {
    const std::string path = pathOf("history.txt");
    history::save(path, { "1 + 2 = 3", "sqrt(4) = 2" });

    std::ifstream in(path, std::ios::binary);
    const std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    EXPECT_EQ(content, "1 + 2 = 3\nsqrt(4) = 2\n");
}

TEST_F(HistoryFileTest, SaveOverwritesExistingFile) {
    const std::string path = pathOf("history.txt");
    history::save(path, { "1 + 1 = 2", "2 + 2 = 4", "3 + 3 = 6" });
    history::save(path, { "5 * 5 = 25" });

    EXPECT_EQ(history::load(path).records, (std::vector<std::string>{"5 * 5 = 25"}));
}

TEST_F(HistoryFileTest, SaveEmptyHistoryCreatesEmptyFile) {
    const std::string path = pathOf("empty.txt");
    history::save(path, {});

    EXPECT_TRUE(history::fileExists(path));
    EXPECT_TRUE(history::load(path).records.empty());
}

TEST_F(HistoryFileTest, LoadSkipsInvalidAndBlankLines) {
    writeRaw("mixed.txt",
        "9 + 16 = 25\n"
        "\n"
        "это не запись\n"
        "   \n"
        "sqrt(25) = 5\n"
        "1 + = 2\n");

    const history::LoadResult loaded = history::load(pathOf("mixed.txt"));

    EXPECT_EQ(loaded.records, (std::vector<std::string>{"9 + 16 = 25", "sqrt(25) = 5"}));
    EXPECT_EQ(loaded.skipped, 2u);  // пустые строки не считаются
}

TEST_F(HistoryFileTest, LoadHandlesWindowsLineEndingsAndBom) {
    writeRaw("win.txt", "\xEF\xBB\xBF" "9 + 16 = 25\r\nsqrt(25) = 5\r\n");

    const history::LoadResult loaded = history::load(pathOf("win.txt"));

    EXPECT_EQ(loaded.records, (std::vector<std::string>{"9 + 16 = 25", "sqrt(25) = 5"}));
    EXPECT_EQ(loaded.skipped, 0u);
}

TEST_F(HistoryFileTest, LoadHandlesMissingTrailingNewlineAndSurroundingSpaces) {
    writeRaw("a.txt", "  1 + 2 = 3  \n4 * 5 = 20");
    EXPECT_EQ(history::load(pathOf("a.txt")).records, (std::vector<std::string>{"1 + 2 = 3", "4 * 5 = 20"}));
}

TEST_F(HistoryFileTest, LoadEmptyFile) {
    writeRaw("empty.txt", "");
    const history::LoadResult loaded = history::load(pathOf("empty.txt"));
    EXPECT_TRUE(loaded.records.empty());
    EXPECT_EQ(loaded.skipped, 0u);
}

TEST_F(HistoryFileTest, LoadBinaryGarbageGivesNoRecords) {
    writeRaw("garbage.bin", std::string("\x00\x01\x02\xFF\xFE garbage \x00", 16));
    EXPECT_TRUE(history::load(pathOf("garbage.bin")).records.empty());
}

TEST_F(HistoryFileTest, LoadMissingFileThrows) {
    EXPECT_FALSE(history::fileExists(pathOf("nope.txt")));
    EXPECT_THROW((void)history::load(pathOf("nope.txt")), std::runtime_error);
}

TEST_F(HistoryFileTest, LoadDirectoryThrows) {
    EXPECT_TRUE(history::fileExists(dir.string()));
    EXPECT_THROW((void)history::load(dir.string()), std::runtime_error);
}

TEST_F(HistoryFileTest, SaveToMissingDirectoryThrows) {
    EXPECT_THROW(history::save(pathOf("no_such_dir/history.txt"), { "1 + 1 = 2" }), std::runtime_error);
}

TEST_F(HistoryFileTest, SaveToDirectoryPathThrows) {
    EXPECT_THROW(history::save(dir.string(), { "1 + 1 = 2" }), std::runtime_error);
}

TEST_F(HistoryFileTest, SupportsUnicodeFileNames) {
    const std::string path = pathOf("история №1.txt");

    history::save(path, { "2 ^ 8 = 256" });

    EXPECT_TRUE(history::fileExists(path));
    EXPECT_EQ(history::load(path).records, (std::vector<std::string>{"2 ^ 8 = 256"}));
}

TEST_F(HistoryFileTest, LoadStopsAtRecordLimit) {
    {
        std::ofstream out(dir / "big.txt");
        for (std::size_t i = 0; i < history::kMaxRecords + 5; ++i) {
            out << "1 + 1 = 2\n";
        }
    }

    const history::LoadResult loaded = history::load(pathOf("big.txt"));

    EXPECT_EQ(loaded.records.size(), history::kMaxRecords);
    EXPECT_TRUE(loaded.truncated);
}

TEST_F(HistoryFileTest, LoadRejectsTooLargeFile) {
    {
        std::ofstream out(dir / "huge.txt", std::ios::binary);
        out.seekp(static_cast<std::streamoff>(history::kMaxFileSize));
        out << "x";
    }
    EXPECT_THROW((void)history::load(pathOf("huge.txt")), std::runtime_error);
}
