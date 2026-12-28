#include "storage.h"

#include "core/time/elapsed_time.h"

namespace {

void fill(uint8_t *block)
{
    for (size_t i = 0; i < SpeedTest::BLOCK_BYTES; i++) block[i] = static_cast<uint8_t>(i);
}

std::optional<uint32_t> per_second(uint32_t ms)
{
    if (ms == 0) return std::nullopt;
    return static_cast<uint32_t>(uint64_t{ SpeedTest::BLOCKS } * SpeedTest::BLOCK_BYTES * 1000 / ms);
}

}   // namespace

SpeedTest::SpeedTest(CardStorage &card, Clock clock, uint8_t *block)
    : card_(card), file_(card.speed_test_file()), clock_(clock), block_(block)
{
}

SpeedTest::~SpeedTest()
{
    if (has_file_) file_.remove();
}

void SpeedTest::end(SpeedTestState state)
{
    if (has_file_) file_.remove();
    has_file_ = false;
    state_ = state;
}

SpeedTestState SpeedTest::step()
{
    if (state_ == SpeedTestState::Reading) read_some();
    else if (state_ == SpeedTestState::Writing && has_file_) write_some();
    else if (state_ == SpeedTestState::Writing) make_file();
    return state_;
}

/* The first block, with the mark, is on top of those that are measured. */
void SpeedTest::make_file()
{
    fill(block_);
    const FileStep made = card_.look().is_mounted ? file_.create(block_, BLOCK_BYTES, clock_()) : FileStep::Failed;
    has_file_ = made == FileStep::Ok;
    if (!has_file_) end(made == FileStep::Full ? SpeedTestState::CardFull : SpeedTestState::NoFile);
    fill(block_);
}

FileStep SpeedTest::write_block()
{
    if (!file_.open_to_write()) return FileStep::Failed;
    ElapsedTime writing;
    writing.start(clock_());
    const FileStep written = file_.write(block_, BLOCK_BYTES);
    spent_ms_ += writing.elapsed(clock_());
    const bool is_closed = file_.close();
    return is_closed || written != FileStep::Ok ? written : FileStep::Failed;
}

bool SpeedTest::read_block()
{
    if (!file_.open_to_read((1 + blocks_done_) * BLOCK_BYTES)) return false;
    ElapsedTime reading;
    reading.start(clock_());
    const bool is_read = file_.read(block_, BLOCK_BYTES);
    spent_ms_ += reading.elapsed(clock_());
    file_.close();
    return is_read;
}

/* A card that was taken out is seen before it is asked for anything, as it would take its time not to answer. */
void SpeedTest::write_some()
{
    ElapsedTime step;
    step.start(clock_());
    FileStep written = card_.look().is_mounted ? FileStep::Ok : FileStep::Failed;
    while (written == FileStep::Ok && blocks_done_ < BLOCKS) {
        written = write_block();
        if (written == FileStep::Ok) blocks_done_++;
        if (step.elapsed(clock_()) >= STEP_MS) break;
    }
    if (written != FileStep::Ok) {
        end(written == FileStep::Full ? SpeedTestState::CardFull : SpeedTestState::WriteFailed);
    } else if (blocks_done_ == BLOCKS) {
        written_per_second_ = per_second(spent_ms_);
        blocks_done_ = 0;
        spent_ms_ = 0;
        state_ = SpeedTestState::Reading;
    }
}

void SpeedTest::read_some()
{
    ElapsedTime step;
    step.start(clock_());
    bool is_read = card_.look().is_mounted;
    while (is_read && blocks_done_ < BLOCKS) {
        is_read = read_block();
        if (is_read) blocks_done_++;
        if (step.elapsed(clock_()) >= STEP_MS) break;
    }
    if (!is_read) {
        end(SpeedTestState::ReadFailed);
    } else if (blocks_done_ == BLOCKS) {
        read_per_second_ = per_second(spent_ms_);
        end(SpeedTestState::Done);
    }
}

int SpeedTest::percent() const
{
    if (state_ == SpeedTestState::Done) return 100;
    const uint32_t before = state_ == SpeedTestState::Reading || state_ == SpeedTestState::ReadFailed ? BLOCKS : 0;
    return static_cast<int>((before + blocks_done_) * 100 / (2 * BLOCKS));
}
