#include <string>

#include "mini_test.hpp"
#include "task_list.hpp"

using ajanda::TaskList;

namespace {
std::string repeat(const std::string& piece, std::size_t times) {
    std::string out;
    for (std::size_t i = 0; i < times; ++i) out += piece;
    return out;
}
}  // namespace

TEST(new_task_list_is_empty) {
    TaskList list;
    CHECK(list.tasks().empty());
    CHECK(!list.find(1).has_value());
}

TEST(add_returns_increasing_ids_and_keeps_order) {
    TaskList list;
    CHECK_EQ(1, *list.add("ilk"));
    CHECK_EQ(2, *list.add("ikinci"));
    CHECK_EQ(std::size_t{2}, list.tasks().size());
    CHECK(list.tasks()[0].title == "ilk");
    CHECK(list.tasks()[1].title == "ikinci");
    CHECK(!list.tasks()[0].done);
}

TEST(add_trims_surrounding_blanks) {
    TaskList list;
    const int id = *list.add("  \t rapor yaz \r\n");
    CHECK(list.find(id)->title == "rapor yaz");
}

TEST(add_rejects_empty_and_blank_titles) {
    TaskList list;
    CHECK(!list.add("").has_value());
    CHECK(!list.add("   \t\n").has_value());
    CHECK(list.tasks().empty());
}

TEST(add_and_rename_reject_titles_with_only_invisible_characters) {
    TaskList list;
    const int id = *list.add("rapor");
    for (const char* title : {"\xC2\xA0", "\xE2\x80\x8B", " \xC2\xA0 \xEF\xBB\xBF"}) {
        CHECK(!list.add(title).has_value());
        CHECK(!list.rename(id, title));
    }
    CHECK(list.find(id)->title == "rapor");
    CHECK(list.add("rapor\xC2\xA0yaz").has_value());  // görünen harf varsa kabul
    CHECK(list.add("ş").has_value());
}

TEST(restore_still_opens_old_records_with_invisible_titles) {
    TaskList list;
    CHECK(list.restore({ajanda::Task{1, "\xC2\xA0", false, 0, {}}}, 2));
    CHECK_EQ(std::size_t{1}, list.tasks().size());
}

TEST(add_rejects_control_characters_inside_title) {
    TaskList list;
    CHECK(!list.add("iki\nsatir").has_value());
    CHECK(!list.add("sek\tme").has_value());
    CHECK(!list.add(std::string_view("sifir\0bayt", 10)).has_value());
}

TEST(title_limit_counts_characters_not_bytes) {
    TaskList list;
    // "ş" UTF-8'de 2 bayttır: 200 karakter = 400 bayt, yine de kabul edilmeli
    CHECK(list.add(repeat("ş", TaskList::kMaxTitleChars)).has_value());
    CHECK(!list.add(repeat("ş", TaskList::kMaxTitleChars + 1)).has_value());
}

TEST(add_rejects_when_list_is_full) {
    TaskList list;
    for (std::size_t i = 0; i < TaskList::kMaxTasks; ++i) list.add("g");
    CHECK(!list.add("fazla").has_value());
    CHECK_EQ(TaskList::kMaxTasks, list.tasks().size());
}
