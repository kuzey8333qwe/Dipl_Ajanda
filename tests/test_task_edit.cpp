#include "mini_test.hpp"
#include "task_list.hpp"

using ajanda::TaskList;

TEST(rename_changes_only_that_task) {
    TaskList list;
    const int a = *list.add("a");
    const int b = *list.add("b");
    CHECK(list.rename(a, "  yeni ad  "));
    CHECK(list.find(a)->title == "yeni ad");
    CHECK(list.find(b)->title == "b");
}

TEST(rename_rejects_invalid_title_and_keeps_old_one) {
    TaskList list;
    const int id = *list.add("eski");
    CHECK(!list.rename(id, "   "));
    CHECK(list.find(id)->title == "eski");
}

TEST(set_done_can_be_toggled) {
    TaskList list;
    const int id = *list.add("a");
    CHECK(list.set_done(id, true));
    CHECK(list.find(id)->done);
    CHECK(list.set_done(id, false));
    CHECK(!list.find(id)->done);
}

TEST(remove_deletes_the_task_and_keeps_the_rest_in_order) {
    TaskList list;
    list.add("a");
    const int b = *list.add("b");
    list.add("c");
    CHECK(list.remove(b));
    CHECK_EQ(std::size_t{2}, list.tasks().size());
    CHECK(list.tasks()[0].title == "a");
    CHECK(list.tasks()[1].title == "c");
    CHECK(!list.remove(b));  // ikinci kez silinemez
}

TEST(removed_id_is_not_reused) {
    TaskList list;
    const int first = *list.add("a");
    list.remove(first);
    CHECK(*list.add("b") != first);
}

TEST(unknown_id_is_reported_for_every_operation) {
    TaskList list;
    list.add("a");
    CHECK(!list.rename(99, "x"));
    CHECK(!list.set_done(99, true));
    CHECK(!list.remove(99));
    CHECK_EQ(std::size_t{1}, list.tasks().size());
    CHECK(!list.tasks()[0].done);
}

TEST(pending_count_ignores_done_tasks) {
    TaskList list;
    CHECK_EQ(std::size_t{0}, list.pending_count());
    const int a = *list.add("a");
    list.add("b");
    list.set_done(a, true);
    CHECK_EQ(std::size_t{1}, list.pending_count());
}
