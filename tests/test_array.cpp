#include "array.hpp"

#include <cppunit/extensions/HelperMacros.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace array_tests {

struct Tracked {
    static int alive;
    static int copies;
    static int moves;

    int value;

    explicit Tracked(int value) : value(value) {
        ++alive;
    }

    Tracked(const Tracked& other) : value(other.value) {
        ++alive;
        ++copies;
    }

    Tracked(Tracked&& other) noexcept : value(other.value) {
        ++alive;
        ++moves;
        other.value = -1;
    }

    Tracked& operator=(const Tracked& other) {
        value = other.value;
        ++copies;
        return *this;
    }

    Tracked& operator=(Tracked&& other) noexcept {
        value = other.value;
        ++moves;
        other.value = -1;
        return *this;
    }

    ~Tracked() {
        --alive;
    }

    static void reset() {
        alive = 0;
        copies = 0;
        moves = 0;
    }

    static void resetCounters() {
        copies = 0;
        moves = 0;
    }
};

int Tracked::alive = 0;
int Tracked::copies = 0;
int Tracked::moves = 0;

struct ThrowingTracked {
    static int alive;
    static int copiesUntilThrow;

    int value;

    explicit ThrowingTracked(int value) : value(value) {
        ++alive;
    }

    ThrowingTracked(const ThrowingTracked& other) : value(other.value) {
        if (copiesUntilThrow == 0) {
            throw std::runtime_error("copy failed");
        }
        if (copiesUntilThrow > 0) {
            --copiesUntilThrow;
        }
        ++alive;
    }

    // Not noexcept on purpose: move_if_noexcept has to fall back to copying.
    ThrowingTracked(ThrowingTracked&& other) noexcept(false) : value(other.value) {
        ++alive;
        other.value = -1;
    }

    ThrowingTracked& operator=(const ThrowingTracked& other) {
        value = other.value;
        return *this;
    }

    ThrowingTracked& operator=(ThrowingTracked&& other) noexcept {
        value = other.value;
        other.value = -1;
        return *this;
    }

    ~ThrowingTracked() {
        --alive;
    }

    static void reset() {
        alive = 0;
        copiesUntilThrow = -1;
    }
};

int ThrowingTracked::alive = 0;
int ThrowingTracked::copiesUntilThrow = -1;

struct Immutable {
    const int value;

    explicit Immutable(int value) : value(value) {}
};

class ArrayTest : public CppUnit::TestFixture {
    CPPUNIT_TEST_SUITE(ArrayTest);
    CPPUNIT_TEST(testDefaultAndCapacityConstructors);
    CPPUNIT_TEST(testInsertAppends);
    CPPUNIT_TEST(testInsertAtArbitraryPositions);
    CPPUNIT_TEST(testInsertGrowth);
    CPPUNIT_TEST(testRemove);
    CPPUNIT_TEST(testIndexing);
    CPPUNIT_TEST(testForwardIterator);
    CPPUNIT_TEST(testTaskExample);
    CPPUNIT_TEST(testReverseIterator);
    CPPUNIT_TEST(testConstIterators);
    CPPUNIT_TEST(testIteratorOperators);
    CPPUNIT_TEST(testHasNextOnLastElement);
    CPPUNIT_TEST(testRangeFor);
    CPPUNIT_TEST(testCopyConstructor);
    CPPUNIT_TEST(testCopyAssignment);
    CPPUNIT_TEST(testSelfAssignment);
    CPPUNIT_TEST(testMoveConstructor);
    CPPUNIT_TEST(testMoveAssignment);
    CPPUNIT_TEST(testTrackedLifetimes);
    CPPUNIT_TEST(testReallocationAndShiftUseMoves);
    CPPUNIT_TEST(testGrowthFactor);
    CPPUNIT_TEST(testInsertGrowthExceptionSafety);
    CPPUNIT_TEST(testInsertExceptionBasicSafety);
    CPPUNIT_TEST(testRemoveExceptionBasicSafety);
    CPPUNIT_TEST(testNonAssignableType);
    CPPUNIT_TEST(testCopyConstructorExceptionSafety);
    CPPUNIT_TEST(testAliasedInsert);
    CPPUNIT_TEST(testConstIteratorDetailed);
    CPPUNIT_TEST(testSwap);
    CPPUNIT_TEST(testCBeginCEndNonEmpty);
    CPPUNIT_TEST(testShiftingWithThrowingType);
    CPPUNIT_TEST(testStrings);
    CPPUNIT_TEST(testEmptyIterators);
    CPPUNIT_TEST_SUITE_END();

public:
    void setUp() override {
        Tracked::reset();
        ThrowingTracked::reset();
    }

    void testDefaultAndCapacityConstructors() {
        Array<int> defaultArray;
        CPPUNIT_ASSERT_EQUAL(0, defaultArray.size());
        CPPUNIT_ASSERT(!defaultArray.iterator().hasNext());
        CPPUNIT_ASSERT(!defaultArray.reverseIterator().hasNext());

        Array<int> zeroCapacity(0);
        CPPUNIT_ASSERT_EQUAL(0, zeroCapacity.size());
        CPPUNIT_ASSERT_EQUAL(0, zeroCapacity.insert(42));
        CPPUNIT_ASSERT_EQUAL(1, zeroCapacity.size());
        CPPUNIT_ASSERT_EQUAL(42, zeroCapacity[0]);

        Array<int> explicitCapacity(3);
        CPPUNIT_ASSERT_EQUAL(0, explicitCapacity.size());
        CPPUNIT_ASSERT_EQUAL(0, explicitCapacity.insert(7));
        CPPUNIT_ASSERT_EQUAL(7, explicitCapacity[0]);
    }

    void testInsertAppends() {
        Array<int> array;
        CPPUNIT_ASSERT_EQUAL(0, array.insert(10));
        CPPUNIT_ASSERT_EQUAL(1, array.insert(20));
        CPPUNIT_ASSERT_EQUAL(2, array.insert(30));

        CPPUNIT_ASSERT_EQUAL(3, array.size());
        CPPUNIT_ASSERT_EQUAL(10, array[0]);
        CPPUNIT_ASSERT_EQUAL(20, array[1]);
        CPPUNIT_ASSERT_EQUAL(30, array[2]);
    }

    void testInsertAtArbitraryPositions() {
        Array<int> array;
        array.insert(10);
        array.insert(30);

        CPPUNIT_ASSERT_EQUAL(1, array.insert(1, 20));
        CPPUNIT_ASSERT_EQUAL(0, array.insert(0, 5));
        CPPUNIT_ASSERT_EQUAL(4, array.insert(array.size(), 40));

        const int expected[] = {5, 10, 20, 30, 40};
        CPPUNIT_ASSERT_EQUAL(5, array.size());
        for (int i = 0; i < array.size(); ++i) {
            CPPUNIT_ASSERT_EQUAL(expected[i], array[i]);
        }
    }

    void testInsertGrowth() {
        Array<int> array;
        for (int i = 0; i < 1000; ++i) {
            CPPUNIT_ASSERT_EQUAL(i, array.insert(i));
        }
        CPPUNIT_ASSERT_EQUAL(1000, array.size());
        for (int i = 0; i < array.size(); ++i) {
            CPPUNIT_ASSERT_EQUAL(i, array[i]);
        }

        for (int i = 0; i < 100; ++i) {
            CPPUNIT_ASSERT_EQUAL(0, array.insert(0, -i - 1));
        }
        CPPUNIT_ASSERT_EQUAL(1100, array.size());
        for (int i = 0; i < 100; ++i) {
            CPPUNIT_ASSERT_EQUAL(-100 + i, array[i]);
        }
        CPPUNIT_ASSERT_EQUAL(0, array[100]);
    }

    void testRemove() {
        Array<int> array;
        for (int i = 0; i < 5; ++i) {
            array.insert(i * 10);
        }

        array.remove(2);
        CPPUNIT_ASSERT_EQUAL(4, array.size());
        CPPUNIT_ASSERT_EQUAL(0, array[0]);
        CPPUNIT_ASSERT_EQUAL(10, array[1]);
        CPPUNIT_ASSERT_EQUAL(30, array[2]);
        CPPUNIT_ASSERT_EQUAL(40, array[3]);

        array.remove(0);
        CPPUNIT_ASSERT_EQUAL(3, array.size());
        CPPUNIT_ASSERT_EQUAL(10, array[0]);
        CPPUNIT_ASSERT_EQUAL(30, array[1]);
        CPPUNIT_ASSERT_EQUAL(40, array[2]);

        array.remove(array.size() - 1);
        CPPUNIT_ASSERT_EQUAL(2, array.size());
        CPPUNIT_ASSERT_EQUAL(10, array[0]);
        CPPUNIT_ASSERT_EQUAL(30, array[1]);

        array.remove(0);
        array.remove(0);
        CPPUNIT_ASSERT_EQUAL(0, array.size());
        CPPUNIT_ASSERT(!array.iterator().hasNext());
    }

    void testIndexing() {
        Array<int> array;
        array.insert(1);
        array.insert(2);
        array.insert(3);

        array[1] = 20;
        CPPUNIT_ASSERT_EQUAL(20, array[1]);
        array[2] *= 3;
        CPPUNIT_ASSERT_EQUAL(9, array[2]);

        const Array<int>& constArray = array;
        CPPUNIT_ASSERT_EQUAL(1, constArray[0]);
        CPPUNIT_ASSERT_EQUAL(20, constArray[1]);
        CPPUNIT_ASSERT_EQUAL(9, constArray[2]);
    }

    void testForwardIterator() {
        Array<int> array;
        for (int i = 1; i <= 5; ++i) {
            array.insert(i);
        }

        std::vector<int> visited;
        for (Array<int>::Iterator it = array.iterator(); it.hasNext(); it.next()) {
            visited.push_back(it.get());
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({1, 2, 3, 4, 5}));

        for (Array<int>::Iterator it = array.iterator(); it.hasNext(); it.next()) {
            it.set(it.get() * 10);
        }
        for (int i = 0; i < array.size(); ++i) {
            CPPUNIT_ASSERT_EQUAL((i + 1) * 10, array[i]);
        }
    }

    void testTaskExample() {
        Array<int> array;
        for (int i = 0; i < 10; ++i) {
            array.insert(i + 1);
        }

        for (int i = 0; i < array.size(); ++i) {
            array[i] *= 2;
        }

        std::vector<int> visited;
        for (Array<int>::Iterator it = array.iterator(); it.hasNext(); it.next()) {
            visited.push_back(it.get());
        }

        const int expected[] = {2, 4, 6, 8, 10, 12, 14, 16, 18, 20};
        CPPUNIT_ASSERT_EQUAL(10, static_cast<int>(visited.size()));
        for (int i = 0; i < 10; ++i) {
            CPPUNIT_ASSERT_EQUAL(expected[i], visited[i]);
        }
    }

    void testReverseIterator() {
        Array<int> array;
        for (int i = 1; i <= 5; ++i) {
            array.insert(i);
        }

        std::vector<int> visited;
        for (Array<int>::Iterator it = array.reverseIterator(); it.hasNext(); it.next()) {
            visited.push_back(it.get());
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({5, 4, 3, 2, 1}));

        Array<int>::Iterator it = array.reverseIterator();
        it.set(50);
        CPPUNIT_ASSERT_EQUAL(50, array[4]);
    }

    void testConstIterators() {
        Array<int> array;
        for (int i = 1; i <= 4; ++i) {
            array.insert(i * 5);
        }

        const Array<int>& constArray = array;

        std::vector<int> visited;
        for (Array<int>::ConstIterator it = constArray.iterator(); it.hasNext(); it.next()) {
            visited.push_back(it.get());
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({5, 10, 15, 20}));

        visited.clear();
        for (Array<int>::ConstIterator it = constArray.reverseIterator(); it.hasNext(); it.next()) {
            visited.push_back(*it);
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({20, 15, 10, 5}));

        Array<int>::ConstIterator converted = array.iterator();
        CPPUNIT_ASSERT_EQUAL(5, converted.get());

        visited.clear();
        for (Array<int>::ConstIterator it = constArray.begin(); it != constArray.end(); ++it) {
            visited.push_back(*it);
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({5, 10, 15, 20}));
    }

    void testIteratorOperators() {
        Array<int> array;
        array.insert(10);
        array.insert(20);
        array.insert(30);

        Array<int>::Iterator it = array.begin();
        CPPUNIT_ASSERT_EQUAL(10, *it);

        Array<int>::Iterator post = it++;
        CPPUNIT_ASSERT_EQUAL(10, *post);
        CPPUNIT_ASSERT_EQUAL(20, *it);

        Array<int>::Iterator& pre = ++it;
        CPPUNIT_ASSERT_EQUAL(30, *it);
        CPPUNIT_ASSERT_EQUAL(30, *pre);

        *post = 100;
        CPPUNIT_ASSERT_EQUAL(100, array[0]);

        ++it;
        CPPUNIT_ASSERT(it == array.end());
        CPPUNIT_ASSERT(!it.hasNext());
        CPPUNIT_ASSERT(array.begin() != array.end());
    }

    void testHasNextOnLastElement() {
        Array<int> array;
        array.insert(10);
        array.insert(20);
        array.insert(30);

        Array<int>::Iterator it = array.iterator();
        CPPUNIT_ASSERT(it.hasNext());
        it.next();
        CPPUNIT_ASSERT(it.hasNext());
        it.next();
        CPPUNIT_ASSERT(it.hasNext());
        CPPUNIT_ASSERT_EQUAL(30, it.get());
        it.next();
        CPPUNIT_ASSERT(!it.hasNext());
        CPPUNIT_ASSERT(it == array.end());

        Array<int>::Iterator reverse = array.reverseIterator();
        CPPUNIT_ASSERT(reverse.hasNext());
        reverse.next();
        CPPUNIT_ASSERT(reverse.hasNext());
        reverse.next();
        CPPUNIT_ASSERT(reverse.hasNext());
        CPPUNIT_ASSERT_EQUAL(10, reverse.get());
        reverse.next();
        CPPUNIT_ASSERT(!reverse.hasNext());

        const Array<int>& constArray = array;
        Array<int>::ConstIterator constIt = constArray.iterator();
        constIt.next();
        constIt.next();
        CPPUNIT_ASSERT(constIt.hasNext());
        constIt.next();
        CPPUNIT_ASSERT(!constIt.hasNext());

        Array<int> empty;
        CPPUNIT_ASSERT(!empty.iterator().hasNext());
        CPPUNIT_ASSERT(!empty.reverseIterator().hasNext());
    }

    void testRangeFor() {
        Array<int> array;
        for (int i = 1; i <= 5; ++i) {
            array.insert(i);
        }

        int sum = 0;
        for (int value : array) {
            sum += value;
        }
        CPPUNIT_ASSERT_EQUAL(15, sum);

        for (int& value : array) {
            value *= 2;
        }
        for (int i = 0; i < array.size(); ++i) {
            CPPUNIT_ASSERT_EQUAL((i + 1) * 2, array[i]);
        }

        const Array<int>& constArray = array;
        sum = 0;
        for (int value : constArray) {
            sum += value;
        }
        CPPUNIT_ASSERT_EQUAL(30, sum);
    }

    void testCopyConstructor() {
        Array<int> original;
        original.insert(1);
        original.insert(2);
        original.insert(3);

        Array<int> copy(original);
        CPPUNIT_ASSERT_EQUAL(3, copy.size());
        CPPUNIT_ASSERT_EQUAL(1, copy[0]);
        CPPUNIT_ASSERT_EQUAL(2, copy[1]);
        CPPUNIT_ASSERT_EQUAL(3, copy[2]);

        copy[0] = 100;
        copy.remove(1);
        CPPUNIT_ASSERT_EQUAL(1, original[0]);
        CPPUNIT_ASSERT_EQUAL(3, original.size());

        original.insert(4);
        CPPUNIT_ASSERT_EQUAL(2, copy.size());

        Array<int> empty;
        Array<int> emptyCopy(empty);
        CPPUNIT_ASSERT_EQUAL(0, emptyCopy.size());
        CPPUNIT_ASSERT_EQUAL(0, emptyCopy.insert(9));
        CPPUNIT_ASSERT_EQUAL(9, emptyCopy[0]);
    }

    void testCopyAssignment() {
        Array<int> source;
        source.insert(1);
        source.insert(2);

        Array<int> target;
        target.insert(7);
        target.insert(8);
        target.insert(9);

        target = source;
        CPPUNIT_ASSERT_EQUAL(2, target.size());
        CPPUNIT_ASSERT_EQUAL(1, target[0]);
        CPPUNIT_ASSERT_EQUAL(2, target[1]);

        target[0] = 50;
        CPPUNIT_ASSERT_EQUAL(1, source[0]);

        source = target;
        CPPUNIT_ASSERT_EQUAL(2, source.size());
        CPPUNIT_ASSERT_EQUAL(50, source[0]);
    }

    void testSelfAssignment() {
        Array<int> array;
        array.insert(1);
        array.insert(2);

        Array<int>& alias = array;
        array = alias;

        CPPUNIT_ASSERT_EQUAL(2, array.size());
        CPPUNIT_ASSERT_EQUAL(1, array[0]);
        CPPUNIT_ASSERT_EQUAL(2, array[1]);
    }

    void testMoveConstructor() {
        Array<int> source;
        source.insert(1);
        source.insert(2);
        source.insert(3);

        Array<int> moved(std::move(source));
        CPPUNIT_ASSERT_EQUAL(3, moved.size());
        CPPUNIT_ASSERT_EQUAL(1, moved[0]);
        CPPUNIT_ASSERT_EQUAL(2, moved[1]);
        CPPUNIT_ASSERT_EQUAL(3, moved[2]);

        CPPUNIT_ASSERT_EQUAL(0, source.size());
        CPPUNIT_ASSERT_EQUAL(0, source.insert(4));
        CPPUNIT_ASSERT_EQUAL(1, source.size());
        CPPUNIT_ASSERT_EQUAL(4, source[0]);
    }

    void testMoveAssignment() {
        Array<int> source;
        source.insert(1);
        source.insert(2);
        source.insert(3);

        Array<int> target;
        target.insert(9);

        target = std::move(source);
        CPPUNIT_ASSERT_EQUAL(3, target.size());
        CPPUNIT_ASSERT_EQUAL(1, target[0]);
        CPPUNIT_ASSERT_EQUAL(2, target[1]);
        CPPUNIT_ASSERT_EQUAL(3, target[2]);

        CPPUNIT_ASSERT_EQUAL(0, source.size());
        CPPUNIT_ASSERT_EQUAL(0, source.insert(5));
        CPPUNIT_ASSERT_EQUAL(5, source[0]);

        Array<int>& alias = target;
        target = std::move(alias);
        CPPUNIT_ASSERT_EQUAL(3, target.size());
        CPPUNIT_ASSERT_EQUAL(1, target[0]);
    }

    void testTrackedLifetimes() {
        {
            Array<Tracked> array;
            for (int i = 0; i < 50; ++i) {
                array.insert(Tracked(i));
            }
            CPPUNIT_ASSERT_EQUAL(50, Tracked::alive);

            array.remove(10);
            CPPUNIT_ASSERT_EQUAL(49, Tracked::alive);

            {
                Array<Tracked> copy(array);
                CPPUNIT_ASSERT_EQUAL(98, Tracked::alive);

                Array<Tracked> moved(std::move(copy));
                CPPUNIT_ASSERT_EQUAL(98, Tracked::alive);
                CPPUNIT_ASSERT_EQUAL(0, copy.size());
            }
            CPPUNIT_ASSERT_EQUAL(49, Tracked::alive);
        }
        CPPUNIT_ASSERT_EQUAL(0, Tracked::alive);
    }

    void testReallocationAndShiftUseMoves() {
        Array<Tracked> array;
        for (int i = 0; i < 8; ++i) {
            array.insert(Tracked(i));
        }
        CPPUNIT_ASSERT_EQUAL(8, Tracked::alive);

        Tracked::resetCounters();
        array.insert(Tracked(8));
        CPPUNIT_ASSERT_EQUAL(9, array.size());
        CPPUNIT_ASSERT_EQUAL(1, Tracked::copies);
        CPPUNIT_ASSERT_EQUAL(8, Tracked::moves);

        Tracked::resetCounters();
        array.insert(0, Tracked(100));
        CPPUNIT_ASSERT_EQUAL(10, array.size());
        CPPUNIT_ASSERT_EQUAL(1, Tracked::copies);
        CPPUNIT_ASSERT_EQUAL(10, Tracked::moves);
        CPPUNIT_ASSERT_EQUAL(100, array[0].value);
        CPPUNIT_ASSERT_EQUAL(8, array[9].value);
    }

    void testGrowthFactor() {
        Array<int> defaultArray;
        CPPUNIT_ASSERT_EQUAL(8, defaultArray.capacity());
        for (int i = 0; i < 8; ++i) {
            defaultArray.insert(i);
        }
        CPPUNIT_ASSERT_EQUAL(8, defaultArray.capacity());
        defaultArray.insert(8);
        CPPUNIT_ASSERT_EQUAL(16, defaultArray.capacity());
        for (int i = 9; i < 16; ++i) {
            defaultArray.insert(i);
        }
        CPPUNIT_ASSERT_EQUAL(16, defaultArray.capacity());
        defaultArray.insert(16);
        CPPUNIT_ASSERT_EQUAL(32, defaultArray.capacity());

        Array<int> explicitCapacity(3);
        CPPUNIT_ASSERT_EQUAL(3, explicitCapacity.capacity());
        for (int i = 0; i < 3; ++i) {
            explicitCapacity.insert(i);
        }
        CPPUNIT_ASSERT_EQUAL(3, explicitCapacity.capacity());
        explicitCapacity.insert(3);
        CPPUNIT_ASSERT_EQUAL(6, explicitCapacity.capacity());
        for (int i = 4; i < 6; ++i) {
            explicitCapacity.insert(i);
        }
        CPPUNIT_ASSERT_EQUAL(6, explicitCapacity.capacity());
        explicitCapacity.insert(6);
        CPPUNIT_ASSERT_EQUAL(12, explicitCapacity.capacity());

        while (explicitCapacity.size() > 0) {
            explicitCapacity.remove(explicitCapacity.size() - 1);
        }
        CPPUNIT_ASSERT_EQUAL(12, explicitCapacity.capacity());

        Array<int> zeroCapacity(0);
        CPPUNIT_ASSERT_EQUAL(0, zeroCapacity.capacity());
        zeroCapacity.insert(0);
        CPPUNIT_ASSERT_EQUAL(8, zeroCapacity.capacity());
    }

    void testInsertGrowthExceptionSafety() {
        {
            Array<ThrowingTracked> array;
            for (int i = 0; i < 8; ++i) {
                array.insert(ThrowingTracked(i));
            }
            CPPUNIT_ASSERT_EQUAL(8, ThrowingTracked::alive);

            ThrowingTracked::copiesUntilThrow = 3;
            bool threw = false;
            try {
                array.insert(ThrowingTracked(8));
            } catch (const std::runtime_error&) {
                threw = true;
            }

            CPPUNIT_ASSERT(threw);
            CPPUNIT_ASSERT_EQUAL(8, array.size());
            CPPUNIT_ASSERT_EQUAL(8, ThrowingTracked::alive);
            for (int i = 0; i < array.size(); ++i) {
                CPPUNIT_ASSERT_EQUAL(i, array[i].value);
            }

            ThrowingTracked::copiesUntilThrow = -1;
            array.insert(ThrowingTracked(8));
            CPPUNIT_ASSERT_EQUAL(9, array.size());
            CPPUNIT_ASSERT_EQUAL(8, array[8].value);
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);
    }

    void testInsertExceptionBasicSafety() {
        {
            Array<ThrowingTracked> array;
            for (int i = 0; i < 5; ++i) {
                array.insert(ThrowingTracked(i));
            }
            CPPUNIT_ASSERT_EQUAL(5, ThrowingTracked::alive);

            ThrowingTracked::copiesUntilThrow = 0;
            bool threw = false;
            try {
                array.insert(1, ThrowingTracked(99));
            } catch (const std::runtime_error&) {
                threw = true;
            }

            CPPUNIT_ASSERT(threw);
            CPPUNIT_ASSERT_EQUAL(5, array.size());
            CPPUNIT_ASSERT_EQUAL(5, ThrowingTracked::alive);
            for (int i = 0; i < array.size(); ++i) {
                CPPUNIT_ASSERT_EQUAL(i, array[i].value);
            }

            ThrowingTracked::copiesUntilThrow = 3;
            threw = false;
            try {
                array.insert(1, ThrowingTracked(99));
            } catch (const std::runtime_error&) {
                threw = true;
            }

            CPPUNIT_ASSERT(threw);
            CPPUNIT_ASSERT_EQUAL(array.size(), ThrowingTracked::alive);
            for (int i = 0; i < array.size(); ++i) {
                CPPUNIT_ASSERT_EQUAL(i, array[i].value);
            }

            ThrowingTracked::copiesUntilThrow = -1;
            array.insert(ThrowingTracked(42));
            CPPUNIT_ASSERT_EQUAL(array.size(), ThrowingTracked::alive);
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);
    }

    void testRemoveExceptionBasicSafety() {
        {
            Array<ThrowingTracked> array;
            for (int i = 0; i < 5; ++i) {
                array.insert(ThrowingTracked(i));
            }
            CPPUNIT_ASSERT_EQUAL(5, ThrowingTracked::alive);

            ThrowingTracked::copiesUntilThrow = 0;
            bool threw = false;
            try {
                array.remove(1);
            } catch (const std::runtime_error&) {
                threw = true;
            }

            CPPUNIT_ASSERT(threw);
            CPPUNIT_ASSERT_EQUAL(1, array.size());
            CPPUNIT_ASSERT_EQUAL(0, array[0].value);
            CPPUNIT_ASSERT_EQUAL(array.size(), ThrowingTracked::alive);

            ThrowingTracked::copiesUntilThrow = -1;
            array.insert(ThrowingTracked(9));
            CPPUNIT_ASSERT_EQUAL(2, array.size());
            CPPUNIT_ASSERT_EQUAL(9, array[1].value);
            CPPUNIT_ASSERT_EQUAL(2, ThrowingTracked::alive);
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);

        {
            Array<ThrowingTracked> array;
            for (int i = 0; i < 5; ++i) {
                array.insert(ThrowingTracked(i));
            }

            ThrowingTracked::copiesUntilThrow = 2;
            bool threw = false;
            try {
                array.remove(0);
            } catch (const std::runtime_error&) {
                threw = true;
            }

            CPPUNIT_ASSERT(threw);
            CPPUNIT_ASSERT_EQUAL(2, array.size());
            CPPUNIT_ASSERT_EQUAL(1, array[0].value);
            CPPUNIT_ASSERT_EQUAL(2, array[1].value);
            CPPUNIT_ASSERT_EQUAL(array.size(), ThrowingTracked::alive);

            ThrowingTracked::copiesUntilThrow = -1;
            array.remove(0);
            CPPUNIT_ASSERT_EQUAL(1, array.size());
            CPPUNIT_ASSERT_EQUAL(2, array[0].value);
            CPPUNIT_ASSERT_EQUAL(1, ThrowingTracked::alive);
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);

        {
            Array<ThrowingTracked> array;
            for (int i = 0; i < 5; ++i) {
                array.insert(ThrowingTracked(i));
            }

            array.remove(0);
            CPPUNIT_ASSERT_EQUAL(4, array.size());
            CPPUNIT_ASSERT_EQUAL(1, array[0].value);
            CPPUNIT_ASSERT_EQUAL(4, array[3].value);
            CPPUNIT_ASSERT_EQUAL(4, ThrowingTracked::alive);

            array.remove(array.size() - 1);
            CPPUNIT_ASSERT_EQUAL(3, array.size());
            CPPUNIT_ASSERT_EQUAL(3, ThrowingTracked::alive);
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);
    }

    void testNonAssignableType() {
        Array<Immutable> array;
        for (int i = 0; i < 5; ++i) {
            CPPUNIT_ASSERT_EQUAL(i, array.insert(Immutable(i * 10)));
        }

        CPPUNIT_ASSERT_EQUAL(0, array.insert(0, Immutable(99)));
        CPPUNIT_ASSERT_EQUAL(3, array.insert(3, Immutable(77)));

        const int afterInsert[] = {99, 0, 10, 77, 20, 30, 40};
        CPPUNIT_ASSERT_EQUAL(7, array.size());
        for (int i = 0; i < array.size(); ++i) {
            CPPUNIT_ASSERT_EQUAL(afterInsert[i], array[i].value);
        }

        array.remove(3);
        array.remove(0);
        const int afterRemove[] = {0, 10, 20, 30, 40};
        CPPUNIT_ASSERT_EQUAL(5, array.size());
        for (int i = 0; i < array.size(); ++i) {
            CPPUNIT_ASSERT_EQUAL(afterRemove[i], array[i].value);
        }

        Array<Immutable> copy(array);
        CPPUNIT_ASSERT_EQUAL(5, copy.size());
        copy.insert(Immutable(50));
        CPPUNIT_ASSERT_EQUAL(5, array.size());

        Array<Immutable> assigned;
        assigned = copy;
        CPPUNIT_ASSERT_EQUAL(6, assigned.size());
        CPPUNIT_ASSERT_EQUAL(50, assigned[5].value);

        assigned = std::move(copy);
        CPPUNIT_ASSERT_EQUAL(6, assigned.size());
        CPPUNIT_ASSERT_EQUAL(0, copy.size());
        CPPUNIT_ASSERT_EQUAL(6, assigned.insert(Immutable(60)));
        CPPUNIT_ASSERT_EQUAL(60, assigned[6].value);
    }

    void testCopyConstructorExceptionSafety() {
        {
            Array<ThrowingTracked> original;
            for (int i = 0; i < 5; ++i) {
                original.insert(ThrowingTracked(i));
            }
            CPPUNIT_ASSERT_EQUAL(5, ThrowingTracked::alive);

            ThrowingTracked::copiesUntilThrow = 2;
            bool threw = false;
            try {
                Array<ThrowingTracked> copy(original);
                CPPUNIT_ASSERT(false);
            } catch (const std::runtime_error&) {
                threw = true;
            }

            ThrowingTracked::copiesUntilThrow = -1;
            CPPUNIT_ASSERT(threw);
            CPPUNIT_ASSERT_EQUAL(5, original.size());
            CPPUNIT_ASSERT_EQUAL(5, ThrowingTracked::alive);
            for (int i = 0; i < original.size(); ++i) {
                CPPUNIT_ASSERT_EQUAL(i, original[i].value);
            }
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);
    }

    void testAliasedInsert() {
        Array<int> array;
        array.insert(1);
        array.insert(2);
        array.insert(3);

        array.insert(0, array[2]);
        const int expected[] = {3, 1, 2, 3};
        CPPUNIT_ASSERT_EQUAL(4, array.size());
        for (int i = 0; i < array.size(); ++i) {
            CPPUNIT_ASSERT_EQUAL(expected[i], array[i]);
        }

        array.insert(array.size(), array[0]);
        CPPUNIT_ASSERT_EQUAL(5, array.size());
        CPPUNIT_ASSERT_EQUAL(3, array[4]);

        Array<int> full(8);
        for (int i = 0; i < 8; ++i) {
            full.insert(i);
        }
        full.insert(0, full[7]);
        CPPUNIT_ASSERT_EQUAL(9, full.size());
        CPPUNIT_ASSERT_EQUAL(7, full[0]);
        CPPUNIT_ASSERT_EQUAL(7, full[8]);
    }

    void testConstIteratorDetailed() {
        Array<int> array;
        for (int i = 1; i <= 4; ++i) {
            array.insert(i * 5);
        }

        const Array<int>& constArray = array;

        // cbegin/cend non-empty
        std::vector<int> visited;
        for (Array<int>::ConstIterator it = constArray.cbegin(); it != constArray.cend(); ++it) {
            visited.push_back(*it);
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({5, 10, 15, 20}));

        // get/set via ConstIterator is read-only: only get() exists.
        Array<int>::ConstIterator it = constArray.iterator();
        CPPUNIT_ASSERT_EQUAL(5, it.get());
        it.next();
        CPPUNIT_ASSERT_EQUAL(10, it.get());

        // reverse const iterator
        visited.clear();
        for (Array<int>::ConstIterator rit = constArray.reverseIterator(); rit.hasNext(); rit.next()) {
            visited.push_back(rit.get());
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({20, 15, 10, 5}));

        // conversion from non-const iterator
        Array<int>::Iterator nit = array.begin();
        Array<int>::ConstIterator cit(nit);
        CPPUNIT_ASSERT_EQUAL(5, cit.get());
        ++cit;
        CPPUNIT_ASSERT_EQUAL(10, cit.get());

        // equality between converted and native const iterators
        CPPUNIT_ASSERT(cit != constArray.cbegin());
    }

    void testSwap() {
        Array<int> a;
        a.insert(1);
        a.insert(2);

        Array<int> b;
        b.insert(7);
        b.insert(8);
        b.insert(9);

        a.swap(b);
        CPPUNIT_ASSERT_EQUAL(3, a.size());
        CPPUNIT_ASSERT_EQUAL(7, a[0]);
        CPPUNIT_ASSERT_EQUAL(8, a[1]);
        CPPUNIT_ASSERT_EQUAL(9, a[2]);
        CPPUNIT_ASSERT_EQUAL(2, b.size());
        CPPUNIT_ASSERT_EQUAL(1, b[0]);
        CPPUNIT_ASSERT_EQUAL(2, b[1]);

        // swap with self is safe
        a.swap(a);
        CPPUNIT_ASSERT_EQUAL(3, a.size());
        CPPUNIT_ASSERT_EQUAL(7, a[0]);

        // free swap found through ADL
        swap(a, b);
        CPPUNIT_ASSERT_EQUAL(2, a.size());
        CPPUNIT_ASSERT_EQUAL(1, a[0]);
        CPPUNIT_ASSERT_EQUAL(3, b.size());
        CPPUNIT_ASSERT_EQUAL(7, b[0]);
    }

    void testCBeginCEndNonEmpty() {
        Array<int> array;
        for (int i = 1; i <= 3; ++i) {
            array.insert(i);
        }
        const Array<int>& constArray = array;

        std::vector<int> visited;
        for (auto it = constArray.cbegin(); it != constArray.cend(); ++it) {
            visited.push_back(*it);
        }
        CPPUNIT_ASSERT(visited == std::vector<int>({1, 2, 3}));

        // range-for over const array
        int sum = 0;
        for (int v : constArray) {
            sum += v;
        }
        CPPUNIT_ASSERT_EQUAL(6, sum);
    }

    void testShiftingWithThrowingType() {
        // ThrowingTracked has a throwing copy-constructor and a noexcept
        // move-assignment, so shifting never copies.
        {
            Array<ThrowingTracked> array;
            for (int i = 0; i < 8; ++i) {
                array.insert(ThrowingTracked(i));
            }
            ThrowingTracked::copiesUntilThrow = -1;

            // Insert at front forces a shift of all elements.
            array.insert(0, ThrowingTracked(100));
            CPPUNIT_ASSERT_EQUAL(9, array.size());
            CPPUNIT_ASSERT_EQUAL(100, array[0].value);
            for (int i = 1; i < array.size(); ++i) {
                CPPUNIT_ASSERT_EQUAL(i - 1, array[i].value);
            }
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);

        // Remove forces a shift too.
        {
            Array<ThrowingTracked> array;
            for (int i = 0; i < 5; ++i) {
                array.insert(ThrowingTracked(i));
            }
            array.remove(2);
            CPPUNIT_ASSERT_EQUAL(4, array.size());
            CPPUNIT_ASSERT_EQUAL(0, array[0].value);
            CPPUNIT_ASSERT_EQUAL(1, array[1].value);
            CPPUNIT_ASSERT_EQUAL(3, array[2].value);
            CPPUNIT_ASSERT_EQUAL(4, array[3].value);
        }
        CPPUNIT_ASSERT_EQUAL(0, ThrowingTracked::alive);
    }

    void testStrings() {
        Array<std::string> array;
        CPPUNIT_ASSERT_EQUAL(0, array.insert(std::string("one")));
        CPPUNIT_ASSERT_EQUAL(1, array.insert(std::string("two")));
        CPPUNIT_ASSERT_EQUAL(1, array.insert(1, std::string("middle")));

        CPPUNIT_ASSERT_EQUAL(std::string("one"), array[0]);
        CPPUNIT_ASSERT_EQUAL(std::string("middle"), array[1]);
        CPPUNIT_ASSERT_EQUAL(std::string("two"), array[2]);

        array.remove(0);
        CPPUNIT_ASSERT_EQUAL(2, array.size());
        CPPUNIT_ASSERT_EQUAL(std::string("middle"), array[0]);
        CPPUNIT_ASSERT_EQUAL(std::string("two"), array[1]);
    }

    void testEmptyIterators() {
        Array<int> array;
        CPPUNIT_ASSERT(array.begin() == array.end());
        CPPUNIT_ASSERT(array.cbegin() == array.cend());
        CPPUNIT_ASSERT(!array.iterator().hasNext());
        CPPUNIT_ASSERT(!array.reverseIterator().hasNext());

        const Array<int>& constArray = array;
        CPPUNIT_ASSERT(constArray.begin() == constArray.end());
        CPPUNIT_ASSERT(!constArray.reverseIterator().hasNext());
    }
};

} // namespace array_tests

CPPUNIT_TEST_SUITE_REGISTRATION(array_tests::ArrayTest);
