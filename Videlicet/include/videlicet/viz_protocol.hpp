#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Viz Engine 2.8 external command protocol, wire and lexical layer only.
// Evidence: docs/VIZ_COMMAND_PROTOCOL.md (TcpQueue 69C120/69CCA0/69CC10,
// Communication::processCommandNow 550C30, add_command_to_execution_list 54EAE0).
namespace videlicet::viz {

// OTC_Record: [0] is the whole text, [1..n] the separated fields.
class Record {
public:
    Record()=default;
    static Record split(std::string_view text,char separator);
    static Record words(std::string_view text); // Blank-separated argument record.
    const std::string& operator[](std::size_t index) const;
    std::size_t fields() const {return fields_.size();}
    const std::string& whole() const {return whole_;}
private:
    std::string whole_;
    std::vector<std::string> fields_;
};

// TcpQueue: NUL-delimited commands; a trailing fragment waits for more bytes.
class Framer {
public:
    std::vector<std::string> feed(std::string_view bytes);
    const std::string& pending() const {return pending_;}
private:
    std::string pending_;
};

// One command line split as processCommandNow does it.
struct Command {
    std::string number;   // Text before the first blank.
    std::string body;     // After the number and following blanks.
    std::string location; // body before its first blank.
    std::string verb;     // Next blank-delimited word.
    std::string arguments;// Remainder; blanks preserved for *GUI_TEXT locations.
};
// nullopt when no blank follows the number ("need Command number").
std::optional<Command> parse_command(std::string_view raw);
// nullopt for a body without a blank ("need Location").
bool split_body(Command& command);

// convert_timecode_to_frame 5CACC0: 30-count frames, fields at fixed offsets.
std::uint32_t timecode_to_frames(std::string_view hh_mm_ss_ff);
// Global::IntTimeToChar 5C8810.
std::string frames_to_timecode(std::uint32_t frames);
// The TSii's VITC as the pipeline publishes it: 29.97 drop-frame HH:MM:SS:FF. Without a stream timecode (--simvitc) it is
// VitcFromTod (I2JR libtsii TwcShm/TwcVitc.c:217, pipeline 0x405BE8) of the UTC time of day: 30*(ms + 1000*(s + 60*(m % 10)))/1001
// frames into the 10-minute block, the drop-frame holes skipped (frames 00 and 01 of every minute not divisible by 10).
struct Vitc {int hour=0,minute=0,second=0,frame=0;};
Vitc vitc_from_time_of_day(int hour,int minute,int second,int millisecond);
// VideoOutStar::WaitForNextField 00725B10: m_iRetraceCounter = frame + iFrameRate(30) * (s + 60 * (m + 60 * h)) of the raw VITC
// fields. Naive about drop frame: across a minute boundary that drops frames 00 and 01 the counter moves by 3, so on the unit the
// director (AN_DIRECTOR::Update 439100) jumps two extra frames there; across a 10-minute boundary it moves by 1. The same
// count is the engine's current time code (PCLTime), so T<timecode> commands compare against it.
std::uint32_t vitc_retrace_counter(const Vitc& vitc);
constexpr std::uint32_t timecode_window=0x20F580; // check_execution_list 54F190.

enum class TimedKind {video_frame=0,timecode=1,accurate=2};
struct TimedRequest {
    TimedKind kind=TimedKind::timecode;
    std::uint64_t when=0;
    std::string stored; // "-1 " + command text after the schedule token.
    bool timecode_answer=false; // 'T' answers with current/target/delta timecodes.
};
// add_command_to_execution_list: first token, or a second 12-char "Thh:mm:ss:ff"
// token after a command number. Only T/F/V/A prefixes schedule.
std::optional<TimedRequest> parse_timed(std::string_view raw);

// answer_cb / error_cb wire strings (without the terminating NUL).
std::string answer(std::string_view number,std::string_view text);
std::string error(std::string_view number,std::string_view raw_command,std::string_view message);
// processCommandNow: the answer is required unless the number parses as -1.
bool answer_required(std::string_view number);

// S4L: four leading bytes as a big-endian integer, zero padded.
std::int32_t s4l(std::string_view text);

} // namespace videlicet::viz
