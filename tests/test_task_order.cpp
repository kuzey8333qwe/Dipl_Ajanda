#include <string>

#include "mini_test.hpp"
#include "task_list.hpp"

using ajanda::TaskList;

namespace {
TaskList abcd() {
    TaskList list;
    for (const char* title : {"a", "b", "c", "d"}) list.add(title);  // id: 1, 2, 3, 4
    return list;
}

// Sırayı tek dizgide görmek için: "abcd"
std::string order(const TaskList& list) {
    std::string out;
    for (const auto& task : list.tasks()) out += task.title;
    return out;
}
}  // namespace

TEST(move_up_shifts_the_others_down) {
    auto list = abcd();
    CHECK(list.move(3, 0));
    CHECK(order(list) == "cabd");
}

TEST(move_down_shifts_the_others_up) {
    auto list = abcd();
    CHECK(list.move(1, 2));
    CHECK(order(list) == "bcad");
}

TEST(move_to_both_ends) {
    auto list = abcd();
    CHECK(list.move(1, 3));
    CHECK(order(list) == "bcda");
    CHECK(list.move(1, 0));
    CHECK(order(list) == "abcd");
}

TEST(move_to_same_place_changes_nothing) {
    auto list = abcd();
    CHECK(list.move(2, 1));
    CHECK(order(list) == "abcd");
}

TEST(move_rejects_unknown_id_and_out_of_range_index) {
    auto list = abcd();
    CHECK(!list.move(99, 0));
    CHECK(!list.move(1, 4));
    CHECK(order(list) == "abcd");
}

TEST(clear_done_removes_only_done_tasks) {
    auto list = abcd();
    list.set_done(1, true);
    list.set_done(3, true);
    CHECK_EQ(std::size_t{2}, list.clear_done());
    CHECK(order(list) == "bd");
}

TEST(clear_done_with_nothing_done_does_nothing) {
    auto list = abcd();
    CHECK_EQ(std::size_t{0}, list.clear_done());
    CHECK(order(list) == "abcd");
}
