#include <gtest/gtest.h>
#include <string>
#include <utility>
#include "Array.h"

struct Tracker {
    static inline int alive_count = 0;
    static inline int move_count = 0;
    static inline int copy_count = 0;

    int value;

    Tracker(int v = 0) : value(v) {
        ++alive_count;
    }

    Tracker(const Tracker& other) : value(other.value) {
        ++alive_count;
        ++copy_count;
    }

    Tracker(Tracker&& other) noexcept : value(other.value) {
        other.value = -1;
        ++alive_count;
        ++move_count;
    }

    Tracker& operator=(const Tracker& other) {
        value = other.value;
        ++copy_count;
        return *this;
    }

    Tracker& operator=(Tracker&& other) noexcept {
        value = other.value;
        other.value = -1;
        ++move_count;
        return *this;
    }

    ~Tracker() {
        --alive_count;
    }

    static void reset() {
        alive_count = 0;
        move_count = 0;
        copy_count = 0;
    }
};

// 1. Тест конструкторов и базовой вставки в конец
TEST(ArrayTest, DefaultConstructorAndInsertBack) {
    Array<int> arr;
    EXPECT_EQ(arr.size(), 0);

    for (int i = 0; i < 10; ++i) {
        int idx = arr.insert(i * 10);
        EXPECT_EQ(idx, i);
    }

    EXPECT_EQ(arr.size(), 10);
    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(arr[i], i * 10);
    }
}

// 2. Тест вставки по индексу
TEST(ArrayTest, InsertAtIndex) {
    Array<int> arr(2);
    arr.insert(10);
    arr.insert(30);
    arr.insert(1, 20);
    arr.insert(0, 5);
    arr.insert(4, 40);

    ASSERT_EQ(arr.size(), 5);
    EXPECT_EQ(arr[0], 5);
    EXPECT_EQ(arr[1], 10);
    EXPECT_EQ(arr[2], 20);
    EXPECT_EQ(arr[3], 30);
    EXPECT_EQ(arr[4], 40);
}

// 3. Тест вставки элемента из самого себя
TEST(ArrayTest, InsertSelfReference) {
    Array<std::string> arr(2);
    arr.insert("Hello");
    arr.insert("World");
    arr.insert(0, arr[0]);

    ASSERT_EQ(arr.size(), 3);
    EXPECT_EQ(arr[0], "Hello");
    EXPECT_EQ(arr[1], "Hello");
    EXPECT_EQ(arr[2], "World");
}

// 4. Тест удаления элементов
TEST(ArrayTest, RemoveElements) {
    Array<int> arr;
    for (int i = 1; i <= 5; ++i) {
        arr.insert(i);
    }

    arr.remove(0);
    EXPECT_EQ(arr.size(), 4);
    EXPECT_EQ(arr[0], 2);

    arr.remove(1);
    EXPECT_EQ(arr.size(), 3);
    EXPECT_EQ(arr[1], 4);

    arr.remove(2);
    EXPECT_EQ(arr.size(), 2);
    EXPECT_EQ(arr[0], 2);
    EXPECT_EQ(arr[1], 4);
}

// 5. Тест работы со сложными типами (std::string)
TEST(ArrayTest, NonTrivialTypesString) {
    Array<std::string> arr(2);
    arr.insert("First very long string to avoid SSO");
    arr.insert("Second very long string to avoid SSO");
    arr.insert("Third very long string to avoid SSO"); // проверка переаллокации строк

    EXPECT_EQ(arr.size(), 3);
    EXPECT_EQ(arr[0], "First very long string to avoid SSO");
    EXPECT_EQ(arr[2], "Third very long string to avoid SSO");

    arr.remove(1);
    EXPECT_EQ(arr.size(), 2);
    EXPECT_EQ(arr[1], "Third very long string to avoid SSO");
}

// 6. Тест жизненного цикла объектов: деструкторы и move-семантика
TEST(ArrayTest, DestructorsAndMoveSemantics) {
    Tracker::reset();
    {
        Array<Tracker> arr(2);
        arr.insert(Tracker(1));
        arr.insert(Tracker(2));
        EXPECT_EQ(Tracker::alive_count, 2);

        // При вставке 3-го элемента произойдет расширение памяти:
        // существующие элементы должны переместиться (move), а не скопироваться
        Tracker::move_count = 0;
        Tracker::copy_count = 0;
        arr.insert(Tracker(3));

        EXPECT_EQ(Tracker::alive_count, 3);
        EXPECT_GE(Tracker::move_count, 2);
        EXPECT_EQ(Tracker::copy_count, 1);

        arr.remove(0);
        EXPECT_EQ(Tracker::alive_count, 2);
    }
    // После выхода из блока деструктор Array уничтожает все оставшиеся объекты
    EXPECT_EQ(Tracker::alive_count, 0);
}

// 7. Тест Правила пяти: копирование и перемещение массива
TEST(ArrayTest, CopyAndMoveArray) {
    Array<int> original;
    original.insert(100);
    original.insert(200);

    // Конструктор копирования (глубокая копия)
    Array<int> copy(original);
    copy[0] = 999;
    EXPECT_EQ(original[0], 100); // оригинал не изменился
    EXPECT_EQ(copy[0], 999);

    // Оператор присваивания копированием
    Array<int> assigned;
    assigned.insert(1);
    assigned = original;
    assigned[1] = 888;
    EXPECT_EQ(original[1], 200);
    EXPECT_EQ(assigned[1], 888);

    // Конструктор перемещения
    Array<int> moved(std::move(original));
    EXPECT_EQ(moved.size(), 2);
    EXPECT_EQ(moved[0], 100);
    EXPECT_EQ(original.size(), 0); // перемещенный массив обнулен
}

// 8. Тест прямого и обратного итераторов
TEST(ArrayTest, Iterators) {
    Array<int> arr;
    for (int i = 1; i <= 4; ++i) {
        arr.insert(i); // [1, 2, 3, 4]
    }

    // Прямой обход и изменение через set()
    int expected = 1;
    for (auto it = arr.iterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), expected);
        it.set(it.get() * 10);
        ++expected;
    }

    // Обратный обход
    int expected_rev = 40;
    for (auto it = arr.reverseIterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), expected_rev);
        expected_rev -= 10;
    }
}

// 9. Тест константных итераторов и пустого массива
TEST(ArrayTest, ConstIteratorsAndEmptyArray) {
    Array<int> empty_arr;
    EXPECT_FALSE(empty_arr.iterator().hasNext());
    EXPECT_FALSE(empty_arr.reverseIterator().hasNext());

    Array<int> arr;
    arr.insert(7);
    arr.insert(8);

    const Array<int>& const_ref = arr;
    int sum = 0;
    for (auto it = const_ref.iterator(); it.hasNext(); it.next()) {
        sum += it.get();
    }
    EXPECT_EQ(sum, 15);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
