#include <cstddef>
#include <cstdint>
#include <cstring>

#include <unity.h>

#include "JournalCore.h"

namespace {

constexpr std::size_t BATCH_SIZE = 8;

} // namespace

void setUp() {
}

void tearDown() {
}

void testAddStoresEvent() {
    JournalRing ring;
    const JournalAddStatus status =
        ring.add(100, "a1b2c3", OfflineDecision::ALLOWED, OfflineReason::LOCAL_ALLOWED);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(JournalAddStatus::STORED),
                            static_cast<uint8_t>(status));
    TEST_ASSERT_EQUAL_UINT32(1, ring.size());
    TEST_ASSERT_TRUE(ring.hasEvents());

    OfflineEvent event{};
    TEST_ASSERT_EQUAL_UINT32(1, ring.snapshot(&event, 1));
    TEST_ASSERT_EQUAL_UINT32(1, event.eventId);
    TEST_ASSERT_EQUAL_UINT32(100, event.uptimeMs);
    TEST_ASSERT_EQUAL_STRING("a1b2c3", event.uid);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(OfflineDecision::ALLOWED),
                            static_cast<uint8_t>(event.decision));
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(OfflineReason::LOCAL_ALLOWED),
                            static_cast<uint8_t>(event.reason));
}

void testSnapshotKeepsInsertionOrder() {
    JournalRing ring;
    ring.add(10, "u1", OfflineDecision::ALLOWED, OfflineReason::LOCAL_ALLOWED);
    ring.add(20, "u2", OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);
    ring.add(30, "u3", OfflineDecision::ERROR, OfflineReason::CACHE_UNAVAILABLE);

    OfflineEvent batch[BATCH_SIZE] = {};
    TEST_ASSERT_EQUAL_UINT32(2, ring.snapshot(batch, 2));
    TEST_ASSERT_EQUAL_UINT32(1, batch[0].eventId);
    TEST_ASSERT_EQUAL_UINT32(2, batch[1].eventId);

    TEST_ASSERT_EQUAL_UINT32(3, ring.snapshot(batch, BATCH_SIZE));
    TEST_ASSERT_EQUAL_UINT32(1, batch[0].eventId);
    TEST_ASSERT_EQUAL_UINT32(2, batch[1].eventId);
    TEST_ASSERT_EQUAL_UINT32(3, batch[2].eventId);
    TEST_ASSERT_EQUAL_STRING("u1", batch[0].uid);
    TEST_ASSERT_EQUAL_STRING("u3", batch[2].uid);
}

void testOverflowDropsOldest() {
    JournalRing ring;
    for (std::size_t i = 0; i < JournalRing::CAPACITY; ++i) {
        const JournalAddStatus status = ring.add(
            static_cast<uint32_t>(i), "full", OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);
        TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(JournalAddStatus::STORED),
                                static_cast<uint8_t>(status));
    }
    TEST_ASSERT_EQUAL_UINT32(JournalRing::CAPACITY, ring.size());

    const JournalAddStatus status = ring.add(
        JournalRing::CAPACITY, "extra", OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);
    TEST_ASSERT_EQUAL_UINT8(static_cast<uint8_t>(JournalAddStatus::STORED_DROPPED_OLDEST),
                            static_cast<uint8_t>(status));
    TEST_ASSERT_EQUAL_UINT32(JournalRing::CAPACITY, ring.size());

    OfflineEvent first{};
    TEST_ASSERT_EQUAL_UINT32(1, ring.snapshot(&first, 1));
    TEST_ASSERT_EQUAL_UINT32(2, first.eventId);

    OfflineEvent all[JournalRing::CAPACITY] = {};
    TEST_ASSERT_EQUAL_UINT32(JournalRing::CAPACITY, ring.snapshot(all, JournalRing::CAPACITY));
    TEST_ASSERT_EQUAL_UINT32(2, all[0].eventId);
    TEST_ASSERT_EQUAL_UINT32(JournalRing::CAPACITY + 1, all[JournalRing::CAPACITY - 1].eventId);
    TEST_ASSERT_EQUAL_STRING("extra", all[JournalRing::CAPACITY - 1].uid);
}

void testAckThroughRemovesUpToId() {
    JournalRing ring;
    ring.add(10, "u1", OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);
    ring.add(20, "u2", OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);
    ring.add(30, "u3", OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);

    ring.ackThrough(0);
    TEST_ASSERT_EQUAL_UINT32(3, ring.size());

    ring.ackThrough(2);
    TEST_ASSERT_EQUAL_UINT32(1, ring.size());
    OfflineEvent event{};
    TEST_ASSERT_EQUAL_UINT32(1, ring.snapshot(&event, 1));
    TEST_ASSERT_EQUAL_UINT32(3, event.eventId);

    ring.ackThrough(10);
    TEST_ASSERT_EQUAL_UINT32(0, ring.size());
    TEST_ASSERT_FALSE(ring.hasEvents());
}

void testBootIdFormatsSixteenHexDigits() {
    char bootId[17] = {};
    formatBootId(0x0123456789ABCDEFULL, bootId, sizeof(bootId));
    TEST_ASSERT_EQUAL_STRING("0123456789abcdef", bootId);

    char padded[17] = {};
    formatBootId(0x42, padded, sizeof(padded));
    TEST_ASSERT_EQUAL_STRING("0000000000000042", padded);
    TEST_ASSERT_EQUAL_UINT32(16, std::strlen(padded));

    char other[17] = {};
    formatBootId(0x42 + 1, other, sizeof(other));
    TEST_ASSERT_TRUE(std::strcmp(padded, other) != 0);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(testAddStoresEvent);
    RUN_TEST(testSnapshotKeepsInsertionOrder);
    RUN_TEST(testOverflowDropsOldest);
    RUN_TEST(testAckThroughRemovesUpToId);
    RUN_TEST(testBootIdFormatsSixteenHexDigits);
    return UNITY_END();
}
