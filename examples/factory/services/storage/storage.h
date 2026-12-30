/**
 * @file  storage.h
 * @brief The SD card: whether one is in, mounting it, how large and how fast it is, and a test of its speed.
 *
 * UI thread only, all of it. That thread has the board lock, so nobody who takes it is inside a file of the card
 * meanwhile; one that reads or writes a long file is between two of its blocks. The audio thread, which plays from the
 * card, and USB Disk do not take it. They have the lock of the SPI bus, and an unmount waits for that one, up to 100 ms.
 * Two have neither, and an unmount can hit them inside a read or a write: the task of BadUSB, which reads its script, and
 * on a board with a keyboard that of the NES emulator, with the game and its settings. No task of the web server does;
 * tools/web_card_lock_test.py looks for the usual ways to forget the lock there, and says what it cannot see. Reading and
 * writing files is not here: that is stdio on "/sd".
 *
 * What takes long is done in steps, so that the thread draws and hears a person between them: CardMount and SpeedTest.
 * Whoever starts one shows it first and calls step() only once it is on the display.
 */
#pragma once

#include "core/time/clock.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

enum class SlotState : uint8_t {
    Empty,
    HasCard,
    Unknown,            /* this board cannot see it, and nothing is mounted. A mounted card is HasCard */
};

enum class CardKind : uint8_t { Unknown, Mmc, Sdsc, Sdhc };

struct CardState {
    SlotState slot = SlotState::Empty;
    bool is_mounted = false;
    bool has_failed = false;                /* not mounted, and the last CardMount that came to its end had no success */
    CardKind kind = CardKind::Unknown;      /* this and the size only when mounted */
    uint64_t bytes = 0;                     /* 0: it did not say */
};

inline bool operator==(const CardState &one, const CardState &other)
{
    return one.slot == other.slot && one.is_mounted == other.is_mounted && one.has_failed == other.has_failed &&
           one.kind == other.kind && one.bytes == other.bytes;
}

struct CardSpace {
    uint64_t total, free;                   /* bytes */
};

enum class FileStep : uint8_t { Ok, Full, Failed };

/* The file of a SpeedTest. A card has one at most, and an unmount removes it first.
 *
 * It is open only within one step: others mount the card again without asking anybody, and then a file number that was
 * kept is that of the next file somebody opens. So it is looked at each time it is opened and before it is removed: the
 * name, how long it is and the first block, which has the number of the test in it. If it is another one, it is let be. */
class SpeedTestFile {
public:
    /* Makes the file with this block in it, and only under a name that nobody has; block gets the mark and the number of
     * the test. What an earlier test left behind when the watch lost its power is removed, if its name and its first
     * block say that it is one. If the power went while it was made it can be empty: that one stays, as it could be
     * somebody's, and with three of them on the card a test ends with NoFile. */
    virtual FileStep create(uint8_t *block, size_t bytes, uint32_t test) = 0;

    virtual bool open_to_write() = 0;                               /* at its end. false: it is not there any more */
    virtual bool open_to_read(uint32_t from) = 0;
    virtual FileStep write(const uint8_t *block, size_t bytes) = 0;
    virtual bool read(uint8_t *block, size_t bytes) = 0;            /* false: not all of them */
    virtual bool close() = 0;                                       /* false: not all that was written is on the card */

    virtual void remove() = 0;                                      /* nothing if there is none */
    virtual void forget() = 0;                                      /* it is out of reach: its card was taken out */
    virtual bool is_there() const = 0;                              /* from create() to remove() or forget() */

protected:
    ~SpeedTestFile() = default;
};

class CardStorage {
public:
    /* Quick, twice a second is fine. A card that was taken out is unmounted here, but not before two looks at least 0.5 s
     * and at most 5 s apart have seen an empty slot, and none between them a card: a pin that cannot be read says the same.
     * While another task keeps the bus it stays mounted, and in doubt. */
    virtual CardState look() = 0;

    /* From the loop, in every round: the second of these looks, when nobody else comes back for it. It does nothing while there
     * is no doubt, and while somebody else has the bus it leaves the look to the next round. It keeps nothing awake. */
    virtual void poll() = 0;

    /* The last look() saw an empty slot and still calls the card mounted. Until the next one leave it alone: a card that is
     * gone takes its time not to answer. */
    virtual bool may_be_gone() const = 0;

    /* The clock the bus really has for this card, whoever mounted it: the driver never goes above 25 MHz, and the bus
     * rounds down. It reads one sector for that. Nothing: not mounted, a SpeedTest is on, or it cannot be told now. */
    virtual std::optional<uint32_t> bus_speed_hz() = 0;

    /* On a card that has no count of its free clusters stored, or a wrong one, the first time after mounting it reads the
     * whole table, which can take 10 s with a large one: only when somebody asked for it. */
    virtual std::optional<CardSpace> space() = 0;

    /* The same when it can be had soon: from the count that is stored on the card, or from the table of a small one. Reads a
     * few sectors for that. Nothing: only space() could tell, not mounted, or a SpeedTest is on. */
    virtual std::optional<CardSpace> space_if_known() = 0;

    /* A person wants it: keep_mounted() leaves the card alone from now on, until it is taken out or somebody mounts it. A
     * file that is open on the card is lost for whoever has it. false: another task kept the bus, and the card stays
     * mounted. The file of a SpeedTest is gone then too, and the test ends as one that failed. */
    virtual bool unmount() = 0;

    /* look() for the web server, once a second: it also mounts a card that was put in, in one go as mount_card(), unless a
     * person unmounted it or it failed. */
    virtual CardState keep_mounted() = 0;

    /* Only for CardMount and SpeedTest. keep_mounted() mounts nothing between begin_mount() and end_mount(). */
    virtual uint32_t usual_speed_hz() const = 0;    /* of this board; 0: it has no slot */
    virtual void begin_mount() = 0;
    virtual bool mount_at(uint32_t hz) = 0;         /* nothing if it is mounted already, at whatever speed. false: another
                                                     * task kept the bus, so this says nothing about the card */
    virtual void end_mount(bool has_failed) = 0;
    virtual SpeedTestFile &speed_test_file() = 0;

protected:
    ~CardStorage() = default;
};

enum class MountState : uint8_t { Trying, Mounted, Failed, NoCard };     /* Failed also when another task keeps the bus */

enum class MountEffort : uint8_t {
    EverySpeed,
    OnceIfUnseen,       /* a board that cannot see its slot tries only the lowest speed, as there may be no card */
};

/* Tries one speed after the other, the usual one of the board first. Destroyed before its end it tries no further, and
 * whether the web server may mount the card is as it was before.
 *
 * While it is Trying the web server mounts nothing. So that none can be forgotten in that state, it is a member or a
 * local variable: `new CardMount` does not compile.
 *
 * How long one step holds the thread, READ FROM THE DRIVER AND NOT MEASURED: 0.1 to 0.3 s when the card answers, also when
 * it is not FAT; about 0.6 s when it does not, and 2.6 s at worst. The driver has the bus for that long, so on a board whose
 * display is on the same bus nothing is drawn meanwhile, whichever thread it is. */
class CardMount {
public:
    static constexpr size_t MOST_SPEEDS = 5;

    explicit CardMount(CardStorage &card, MountEffort effort = MountEffort::EverySpeed);
    ~CardMount();
    CardMount(const CardMount &) = delete;
    CardMount &operator=(const CardMount &) = delete;
    static void *operator new(size_t) = delete;
    static void *operator new[](size_t) = delete;

    MountState step();                              /* one speed. After the end it does nothing */
    MountState state() const { return state_; }

    size_t speed_count() const { return count_; }
    size_t speeds_tried() const { return tried_; }
    uint32_t next_speed_hz() const;                 /* 0 unless Trying */

private:
    MountState state_with(const CardState &card) const;

    CardStorage &card_;
    std::array<uint32_t, MOST_SPEEDS> speeds_{};
    size_t count_ = 0, tried_ = 0;
    MountState state_ = MountState::Trying;
};

/* All steps in one go. A guess, as above: 2.4 s with a card that does not answer. true: it is mounted. */
bool mount_card(CardStorage &card, MountEffort effort = MountEffort::EverySpeed);

enum class SpeedTestState : uint8_t { Writing, Reading, Done, NoFile, CardFull, WriteFailed, ReadFailed };

/* Writes a file of its own and reads it back. The file is gone when the test has ended, and with the test itself. */
class SpeedTest {
public:
    static constexpr size_t BLOCK_BYTES = 4096;
    static constexpr uint32_t BLOCKS = 64;
    static constexpr uint32_t STEP_MS = 30;         /* one step takes about that long, or one block, and opening the file
                                                     * before, which takes longer the more files the root has. On a card that
                                                     * is nearly full the driver may look for room for seconds, as read there */

    /* block: BLOCK_BYTES of memory for as long as the test lives. Nothing is written before the first step. */
    SpeedTest(CardStorage &card, Clock clock, uint8_t *block);
    ~SpeedTest();
    SpeedTest(const SpeedTest &) = delete;
    SpeedTest &operator=(const SpeedTest &) = delete;

    SpeedTestState step();                          /* after the end it does nothing */
    SpeedTestState state() const { return state_; }
    int percent() const;

    /* Only writing and reading counts, not opening, looking at and closing the file. Nothing: that part did not get to
     * its end, or it took no time that this clock can see. */
    std::optional<uint32_t> written_per_second() const { return written_per_second_; }     /* bytes */
    std::optional<uint32_t> read_per_second() const { return read_per_second_; }

private:
    void lose_card();
    void make_file();
    void write_some();
    void read_some();
    FileStep write_blocks();
    bool read_blocks();
    void end(SpeedTestState state);

    CardStorage &card_;
    SpeedTestFile &file_;
    const Clock clock_;
    uint8_t *const block_;
    SpeedTestState state_ = SpeedTestState::Writing;
    bool has_file_ = false;
    uint32_t blocks_done_ = 0;                      /* of this half */
    uint32_t spent_ms_ = 0;
    std::optional<uint32_t> written_per_second_, read_per_second_;
};

CardStorage &card_storage();

#ifndef ARDUINO
/* What lies in the simulator's slot: for POST /api/_dev/sd and the key F3. The next look() sees it. */
struct SimulatedCard {
    bool is_in = true;
    uint32_t works_up_to_hz = UINT32_MAX;           /* mounts at this speed and below; 0: at none */
    uint32_t try_ms = 0;                            /* what one speed takes */
    uint32_t block_ms = 0;                          /* what one block of a SpeedTest takes */
    uint32_t room_blocks = UINT32_MAX;              /* for a SpeedTest, then it is full */
    bool can_be_read = true;                        /* by a SpeedTest */
    bool has_free_count = true;                     /* stored, for space_if_known() */
    bool is_in_use = false;                         /* another task keeps the bus, so it is neither mounted nor unmounted */
};

SimulatedCard &simulated_card();

/* The next look() says that there is no card. As when a person takes it out while the watch looks away for long enough: with
 * is_in alone it takes two looks half a second apart. */
void take_out_simulated_card();
#endif
