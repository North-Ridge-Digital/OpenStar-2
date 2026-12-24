// GEOM_TEXT::_command 004A23E0: the text and its layout members. The location words are matched by their first four characters in the engine (S4L); the
// table uses the full words below, which the engine also accepts.
#include "videlicet/scene_edit.hpp"

#include "ops.hpp"
#include "stage_data.hpp"

namespace videlicet::scene_edit {

using namespace doc;

namespace {

struct NameValue {
    const char* name;
    std::uint32_t value;
};

// GEOM_TEXT::set_text 0049EAC0: the text gets a line feed unless it already ends in one
std::string with_line_feed(std::string text) {
    if (text.empty() || text.back() != '\n') text += '\n';
    return text;
}

// The engine matches the word with S4L (first four characters, case folded, padded with NUL): SET takes the first name whose four characters agree
std::string first4(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < 4 && i < s.size(); ++i) out += static_cast<char>(std::toupper(static_cast<unsigned char>(s[i])));
    return out;
}

// `<PATH> SET <WORD>` / GET for a member that holds one of a few numbers; `usage` is the engine's error text of a bad word
void add_word(Table<GeomText>& t, const std::string& path, std::uint32_t addr, const std::string& usage, std::vector<NameValue> names, std::function<std::uint32_t(const GeomText&)> get,
              std::function<void(GeomText&, std::uint32_t)> set) {
    t.add(path, "GET", addr, "", "answers the name of the value", [names, get](SceneEditor::Impl&, GeomText& g, const Record&) -> std::string {
        for (const auto& n : names)
            if (n.value == get(g)) return n.name;
        throw CommandError("invalid setting");
    });
    auto& op = t.add(path, "SET", addr, usage, "sets the member from the word (first four characters)", [names, set, usage](SceneEditor::Impl&, GeomText& g, const Record& a) {
        for (const auto& n : names)
            if (first4(a[0]) == first4(n.name)) {
                set(g, n.value);
                return std::string();
            }
        throw CommandError(usage);
    });
    op.emit = [names, get](const GeomText& g) -> std::optional<std::string> {
        for (const auto& n : names)
            if (n.value == get(g)) return std::string(n.name);
        return std::nullopt;
    };
}

Table<GeomText> build() {
    using T = GeomText;
    Table<T> t("GEOM_TEXT", 0x004A23E0);
    // Members set by plain `GEOM_TEXT::set_*` calls (a member store and a rebuild request, 0049E710..0049E7C0) or directly by the command (Hex-Rays of 004A23E0)
    add_real<T>(t, "KERNING", 0x0049E770, "kerning (GEOM_TEXT::set_kerning)", [](const T& g) { return g.kerning; }, [](T& g, double v) { g.kerning = static_cast<float>(v); });
    add_real<T>(t, "LINE_SPACING", 0x0049E710, "line_spacing (GEOM_TEXT::set_line_spacing)", [](const T& g) { return g.line_spacing; }, [](T& g, double v) { g.line_spacing = static_cast<float>(v); });
    add_real<T>(t, "WORD_SPACING", 0x0049E740, "word_spacing (GEOM_TEXT::set_word_spacing)", [](const T& g) { return g.word_spacing; }, [](T& g, double v) { g.word_spacing = static_cast<float>(v); });
    add_real<T>(t, "SHARPEN", 0x004A23E0, "sharpen", [](const T& g) { return g.sharpen; }, [](T& g, double v) { g.sharpen = static_cast<float>(v); });
    add_word(t, "ORIENTATION", 0x0049E7A0, "ORIENTATION SET need LEFT, CENTER, RIGHT or CHAR as parameter", {{"LEFT", 1}, {"RIGHT", 2}, {"CENTER", 3}, {"CHAR", 7}},
             [](const T& g) { return g.orientation; }, [](T& g, std::uint32_t v) { g.orientation = v; });
    add_word(t, "VERTICAL_ORIENTATION", 0x0049E7C0, "VERTICAL_ORIENTATION SET need TOP, CENTER, FIRST_LINE or BOTTOM as parameter", {{"CENTER", 3}, {"TOP", 4}, {"BOTTOM", 5}, {"FIRST_LINE", 6}},
             [](const T& g) { return g.v_orientation; }, [](T& g, std::uint32_t v) { g.v_orientation = v; });
    add_word(t, "QUALITY", 0x004A23E0, "QUALITY SET need NORMAL or HIGH as parameter", {{"NORMAL", 0}, {"HIGH", 1}}, [](const T& g) { return g.text_quality; },
             [](T& g, std::uint32_t v) { g.text_quality = v; });
    add_word(t, "DIRECTION", 0x004A23E0, "Text Direction SET need LEFT_TO_RIGHT, TOP_TO_BOTTOM  as parameter", {{"LEFT_TO_RIGHT", 0}, {"RIGHT_TO_LEFT", 1}, {"TOP_TO_BOTTOM", 2}},
             [](const T& g) { return g.text_direction; }, [](T& g, std::uint32_t v) { g.text_direction = v; });
    {
        // STYLE SET: font_style = -1, then 0 for "T" and 1..4 for "B1".."B4" (the whole word is compared); another word leaves -1
        t.add("STYLE", "GET", 0x004A23E0, "", "answers the style word", [](SceneEditor::Impl&, T& g, const Record&) -> std::string {
            switch (g.font_style) {
                case 0: return "T";
                case 1: return "B1";
                case 2: return "B2";
                case 3: return "B3";
                case 4: return "B4";
                default: return "NONE";
            }
        });
        auto& op = t.add("STYLE", "SET", 0x004A23E0, "T|B1|B2|B3|B4", "font_style = 0 / 1..4, -1 for any other word", [](SceneEditor::Impl&, T& g, const Record& a) {
            g.font_style = 0xFFFFFFFFu;
            if (a[0] == "T") g.font_style = 0;
            else if (a[0] == "B1") g.font_style = 1;
            else if (a[0] == "B2") g.font_style = 2;
            else if (a[0] == "B3") g.font_style = 3;
            else if (a[0] == "B4") g.font_style = 4;
            return std::string();
        });
        op.emit = [](const T& g) -> std::optional<std::string> {
            switch (g.font_style) {
                case 0: return std::string("T");
                case 1: return std::string("B1");
                case 2: return std::string("B2");
                case 3: return std::string("B3");
                case 4: return std::string("B4");
                case 0xFFFFFFFFu: return std::string("NONE");
                default: return std::nullopt;
            }
        };
    }
    add_int<T>(t, "USEFIXED", 0x004A23E0, "fixed_kern_use", [](const T& g) { return std::int64_t(g.fixed_kern_use ? 1 : 0); }, [](T& g, int v) { g.fixed_kern_use = Flag(v != 0); });
    {
        t.add("BBOX_STYLE", "GET", 0x004A23E0, "", "NEW_STYLE or OLD_STYLE", [](SceneEditor::Impl&, T& g, const Record&) { return std::string(g.bbox_method != 0 ? "NEW_STYLE" : "OLD_STYLE"); });
        auto& op = t.add("BBOX_STYLE", "SET", 0x004A23E0, "OLD_STYLE|NEW_STYLE", "bbox_method = (argument != OLD_STYLE)", [](SceneEditor::Impl&, T& g, const Record& a) {
            g.bbox_method = a[0] == "OLD_STYLE" ? 0u : 1u;
            return std::string();
        });
        op.emit = [](const T& g) -> std::optional<std::string> { return std::string(g.bbox_method != 0 ? "NEW_STYLE" : "OLD_STYLE"); };
    }
    {
        // CHAR SET copies the argument text into the character buffer; the document keeps the first byte
        t.add("CHAR", "GET", 0x004A23E0, "", "answers the first byte as a one character text", [](SceneEditor::Impl&, T& g, const Record&) { return std::string(1, static_cast<char>(g.char_orient.byte)); });
        auto& op = t.add("CHAR", "SET", 0x004A23E0, "<text>", "char_orient = first byte of the text (0 for an empty text)", [](SceneEditor::Impl&, T& g, const Record& a) {
            g.char_orient.byte = a[0].empty() ? 0 : static_cast<std::uint8_t>(a[0][0]);
            return std::string();
        });
        op.emit = [](const T& g) -> std::optional<std::string> {
            if (g.char_orient.byte == 0) return std::nullopt;
            return std::string(1, static_cast<char>(g.char_orient.byte));
        };
    }
    add_real<T>(t, "TBOX*WIDTH", 0x004A23E0, "box_width", [](const T& g) { return g.box_width; }, [](T& g, double v) { g.box_width = static_cast<float>(v); });
    add_real<T>(t, "TBOX*HEIGHT", 0x004A23E0, "box_height", [](const T& g) { return g.box_height; }, [](T& g, double v) { g.box_height = static_cast<float>(v); });
    add_int<T>(t, "TBOX*STATE", 0x004A23E0, "box_active", [](const T& g) { return std::int64_t(g.box_active ? 1 : 0); }, [](T& g, int v) { g.box_active = Flag(v != 0); });
    add_int<T>(t, "TBOX*ANYCHAR", 0x004A23E0, "wrap_on_any_char", [](const T& g) { return std::int64_t(g.wrap_on_any_char ? 1 : 0); }, [](T& g, int v) { g.wrap_on_any_char = Flag(v != 0); });
    add_int<T>(t, "TBOX*USE_HEIGHT", 0x004A23E0, "wrap_on_height (the engine matches the word by `USE_`)", [](const T& g) { return std::int64_t(g.wrap_on_height ? 1 : 0); },
               [](T& g, int v) { g.wrap_on_height = Flag(v != 0); });
    {
        // CLOCK*LOOP: clock_loop = atoi != 0, so only 0 and 1 are reachable; GEOM_TEXT::GEOM_TEXT leaves the byte uninitialised and files carry other values
        t.add("CLOCK*LOOP", "GET", 0x004A23E0, "", "answers the byte as %d", [](SceneEditor::Impl&, T& g, const Record&) { return std::to_string(g.clock_loop.byte); });
        auto& op = t.add("CLOCK*LOOP", "SET", 0x004A23E0, "0|1", "clock_loop = atoi != 0", [](SceneEditor::Impl&, T& g, const Record& a) {
            g.clock_loop = Flag(c_atoi(a[0]) != 0);
            return std::string();
        });
        op.emit = [](const T& g) -> std::optional<std::string> { return g.clock_loop.byte == 1 ? std::optional<std::string>("1") : std::nullopt; };  // 0 is the default, other bytes no command reaches
    }
    // The rest of GEOM_TEXT::command 004A23E0's CLOCK branch (the sub word is matched by its first four letters, S4L). The members are the document's; the run time
    // effects of the SETs (clock_init_pressed cleared, clock_begin / clock_end / working_class->old_time from MINTIME / MAXTIME / DIRECTION, clock_format_changed,
    // the rebuild) belong to the running clock text, which the renderer derives from the members. An enum member outside the answers' range answers the stale text
    // of the sprintf buffer in the original: not reconstructed.
    const auto clock_word = [&t](const std::string& path, const std::vector<std::string>& words, std::string error, std::function<std::uint32_t&(T&)> member) {
        t.add(path, "GET", 0x004A23E0, "", "answers " + words[0] + " ...", [path, words, member](SceneEditor::Impl&, T& g, const Record&) {
            const auto v = member(g);
            if (v >= words.size()) throw Unreconstructed("GEOM_TEXT " + path + " GET of the value " + std::to_string(v) + " (the original answers its stale sprintf buffer)");
            return words[v];
        });
        auto& op = t.add(path, "SET", 0x004A23E0, words[0] + "|...", "the word's index; another word is the error", [words, error, member](SceneEditor::Impl&, T& g, const Record& a) {
            for (std::size_t i = 0; i < words.size(); ++i)
                if (a[0] == words[i]) {
                    member(g) = std::uint32_t(i);
                    return std::string();
                }
            throw CommandError(error);
        });
        op.emit = [words, member](const T& g) -> std::optional<std::string> {
            const auto v = member(const_cast<T&>(g));
            if (v == 0 || v >= words.size()) return std::nullopt;
            return words[v];
        };
    };
    clock_word("CLOCK*SYNC", {"COUNT_NOSYNC", "COUNT_SYNC_SEC", "COUNT_SYNC_DIG"}, "Command SYNC SET needs COUNT_NOSYNC or COUNT_SYNC_SEC or COUNT_SYNC_DIG",
             [](T& g) -> std::uint32_t& { return g.clock_sync; });
    clock_word("CLOCK*DEPEND", {"DEPEND_NORMAL", "DEPEND_COUNT", "DEPEND_OFFSET"}, "Command DEPEND SET needs DEPEND_NORMAL or DEPEND_COUNT or DEPEND_OFFSET",
             [](T& g) -> std::uint32_t& { return g.clock_depend; });
    clock_word("CLOCK*DIRECTION", {"UP", "DOWN"}, "Command DIRECTION SET needs UP or DOWN", [](T& g) -> std::uint32_t& { return g.clock_dir; });
    add_int<T>(t, "CLOCK*UPDATE_TEXT", 0x004A23E0, "clock_update_text (atoi != 0; answers 1 / 0)", [](const T& g) { return std::int64_t(g.clock_update_text ? 1 : 0); },
               [](T& g, int v) { g.clock_update_text = Flag(v != 0); });
    add_int<T>(t, "CLOCK*USEFIXED", 0x004A23E0, "clock_fixed_kern_use (atoi != 0)", [](const T& g) { return std::int64_t(g.clock_fixed_kern_use ? 1 : 0); },
               [](T& g, int v) { g.clock_fixed_kern_use = Flag(v != 0); });
    add_int<T>(t, "CLOCK*OFFSET", 0x004A23E0, "clock_offset (atoi)", [](const T& g) { return std::int64_t(std::int32_t(g.clock_offset)); },
               [](T& g, int v) { g.clock_offset = std::uint32_t(v); });
    add_real<T>(t, "CLOCK*FIXED", 0x004A23E0, "clock_fixed_kern", [](const T& g) { return g.clock_fixed_kern; }, [](T& g, double v) { g.clock_fixed_kern = static_cast<float>(v); });
    // MINTIME / MAXTIME: doubles, "%f"
    for (const bool min : {true, false}) {
        const std::string path = min ? "CLOCK*MINTIME" : "CLOCK*MAXTIME";
        t.add(path, "GET", 0x004A23E0, "", "answers the double as %f", [min](SceneEditor::Impl&, T& g, const Record&) { return f6(min ? g.clock_min : g.clock_max); });
        auto& op = t.add(path, "SET", 0x004A23E0, "<float>", "atof of the first argument", [min](SceneEditor::Impl&, T& g, const Record& a) {
            (min ? g.clock_min : g.clock_max) = c_atof(a[0]);
            return std::string();
        });
        op.emit = [min](const T& g) -> std::optional<std::string> { return exact_double(min ? g.clock_min : g.clock_max); };
    }
    t.add("CLOCK*FORMAT", "GET", 0x004A23E0, "", "answers clock_format", [](SceneEditor::Impl&, T& g, const Record&) { return g.clock_format; });
    {
        auto& op = t.add("CLOCK*FORMAT", "SET", 0x004A23E0, "<format>", "clock_format = the first argument", [](SceneEditor::Impl&, T& g, const Record& a) {
            g.clock_format = a[0];
            return std::string();
        });
        // the first argument field only: a format with a space or a quote cannot be written back by one SET
        op.emit = [](const T& g) -> std::optional<std::string> {
            if (g.clock_format.find_first_of(" \t\"{}") != std::string::npos) return std::nullopt;
            return g.clock_format;
        };
    }
    t.add("CLOCK*STATE", "GET", 0x004A23E0, "", "answers clock_active as %d", [](SceneEditor::Impl&, T& g, const Record&) { return std::to_string(g.clock_active ? 1 : 0); });
    t.add("CLOCK*POSITION", "GET", 0x004A23E0, "", "answers clock_pos_gui", [](SceneEditor::Impl&, T& g, const Record&) { return g.clock_pos_gui; });
    // STATE / POSITION / GENERATOR SET (GEOM_TEXT::command 004A23E0). The bound CLOCK object is `clock` (what Save writes as 0227; Load binds it). root_get_object_for_location
    // resolves the pool clocks CLOCK0..CLOCK9 (CLOCKPOOL 00617190); any other location needs the general resolver (it binds whatever object it finds): an explicit stop.
    // clock_is_inserted (the clock text rebuild_object splices into `text`) is run time state: the document text never holds it (Save cuts it out), so the removal
    // POSITION SET makes first is a no-op here. The per-character properties follow an insert / removal (text_changed_for_properties 004A2250, keys 0 / 46): not
    // reconstructed for a text that has properties.
    const auto pool_clock = [](const std::string& location) {
        if (location.size() == 6 && location.compare(0, 5, "CLOCK") == 0 && location[5] >= '0' && location[5] <= '9') return;
        throw Unreconstructed("GEOM_TEXT clock location " + location + " (root_get_object_for_location of an object that is not a pool clock CLOCK0..CLOCK9)");
    };
    t.add("CLOCK*STATE", "SET", 0x004A23E0, "<0|1>", "clock_active = atoi != 0; 1 binds old_clock_location (CLOCK0 when empty), 0 unbinds",
          [pool_clock](SceneEditor::Impl&, T& g, const Record& a) -> std::string {
              const bool on = c_atoi(a[0]) != 0;
              const bool inserted = g.clock_active && g.clock.has_value();  // clock_is_inserted after the last rebuild
              if (on) {
                  if (!inserted && !g.properties.empty())
                      throw Unreconstructed("GEOM_TEXT CLOCK*STATE SET 1 of a text with per character properties (text_changed_for_properties key 0)");
                  const std::string location = !g.old_clock_location.empty() ? g.old_clock_location : g.clock ? *g.clock : std::string("CLOCK0");
                  pool_clock(location);
                  g.clock_active = Flag(true);
                  g.old_clock_location = location;
                  g.clock = location;
                  return std::string();
              }
              if (inserted && !g.properties.empty())
                  throw Unreconstructed("GEOM_TEXT CLOCK*STATE SET 0 of a text with per character properties (text_changed_for_properties key 46)");
              if (g.old_clock_location.empty() && g.clock) g.old_clock_location = *g.clock;  // Load's old_clock_location (kept implicit until the clock is unbound)
              g.clock_active = Flag(false);
              g.clock.reset();
              return std::string();
          });
    t.add("CLOCK*POSITION", "SET", 0x004A23E0, "<line.char|char|-1>", "clock_pos_gui = the argument; clock_position = convert_gui_position 004A0700 of it (0 for -1)",
          [](SceneEditor::Impl& m, T& g, const Record& a) -> std::string {
              const std::string pos = a[0];
              std::uint32_t position = 0;
              if (pos != "-1") {
                  // convert_gui_position(gui_pos, false): "<line>.<char>" or "<char>" (line 1), both 1-based; the index after the matching byte, 0 when none matches
                  if (m.config.font_code != 0)
                      throw Unreconstructed("GEOM_TEXT CLOCK*POSITION SET with font_code " + std::to_string(m.config.font_code) + " (convert_gui_position walks glyph_index)");
                  const auto dot = pos.find('.');
                  const int line = dot == std::string::npos ? 1 : c_atoi(pos.substr(0, dot));
                  const int column = c_atoi(dot == std::string::npos ? pos : pos.substr(dot + 1));
                  int line_no = 1, in_line = 0;
                  for (std::size_t i = 0; i < g.text.size(); ++i, ++in_line) {
                      if (g.text[i] == '\n') {
                          ++line_no;
                          in_line = -1;
                      }
                      if (line_no == line && in_line == column - 1) {
                          position = std::uint32_t(i + 1);
                          break;
                      }
                  }
              }
              g.clock_pos_gui = pos;
              g.clock_position = position;
              return std::string();
          });
    t.add("CLOCK*GENERATOR", "GET", 0x004A23E0, "", "the bound clock's global location, empty without one",
          [](SceneEditor::Impl&, T& g, const Record&) { return g.clock ? *g.clock : std::string(); });
    t.add("CLOCK*GENERATOR", "SET", 0x004A23E0, "<clock location>", "old_clock_location = the argument; binds the clock it names",
          [pool_clock](SceneEditor::Impl&, T& g, const Record& a) -> std::string {
              pool_clock(a[0]);
              g.old_clock_location = a[0];
              g.clock = a[0];
              return std::string();
          });
    // START / STOP / CONT(INUE) / INIT drive the bound CLOCK object: they set the text's DEPEND_COUNT bookkeeping (depend_clock_started / _start_time / _stop_time,
    // clock_init_pressed: run time members, not saved) and hand the GUI "EVENT CLOCK CLOCK_RUNNING_STATE 1|0" (command_cb); INIT hands nothing. Without a bound
    // clock: the error. The answer is empty.
    for (const char* verb : {"START", "STOP", "CONT", "CONTINUE", "INIT"})
        t.add("CLOCK", verb, 0x004A23E0, "", "drives the bound clock", [verb = std::string(verb)](SceneEditor::Impl& m, T& g, const Record&) -> std::string {
            if (!g.clock) throw CommandError("The clock is not active yet!");
            if (verb != "INIT") stage_engine_commands(m).push_back(std::string("EVENT CLOCK CLOCK_RUNNING_STATE ") + (verb == "STOP" ? "0" : "1"));
            return std::string();
        });
    // IME_EDITOR: without a font every verb is the error below. GET answers 1 only for an open editor whose font has a glyph index (Fonts::getHaveGlyphIndex) or with
    // use_old_IME; SET CLOSE clears the flag, OPEN / TEXT open the Windows IME editor (IME_EDITOR::setObjectAndText): not reconstructed. On air (without trio) the
    // command does nothing; the editor is never on air.
    for (const char* verb : {"GET", "SET"})
        t.add("IME_EDITOR", verb, 0x004A23E0, verb == std::string("SET") ? "OPEN|CLOSE|TEXT" : "", "the IME editor flag",
              [verb = std::string(verb)](SceneEditor::Impl&, T& g, const Record& a) -> std::string {
                  if (!g.font) throw CommandError("Location IME_EDITOR needs command SET or GET");
                  if (verb == "GET") {
                      if (!g.is_ime_editor) return "0";
                      throw Unreconstructed("GEOM_TEXT IME_EDITOR GET of an open IME editor (Fonts::getHaveGlyphIndex of the loaded font)");
                  }
                  const auto w = first4(a[0]);
                  if (w == "CLOS") {
                      g.is_ime_editor = Flag(false);
                      return std::string();
                  }
                  if (w == "OPEN" || w == "TEXT") throw Unreconstructed("GEOM_TEXT IME_EDITOR SET " + a[0] + " (opens the Windows IME editor)");
                  throw CommandError("Ime editor SET need OPEN, CLOSE or TEXT as parameter");
              });
    // GLYPH GET answers whether the font has a glyph index (Fonts::getHaveGlyphIndex, or use_old_IME): needs the loaded font. Anything else, or no font, is the error.
    for (const char* verb : {"GET", "SET"})
        t.add("GLYPH", verb, 0x004A23E0, "", "the font's glyph index", [verb = std::string(verb)](SceneEditor::Impl&, T& g, const Record&) -> std::string {
            if (verb != "GET" || !g.font) throw CommandError("Location GLYPH needs has GET only");
            throw Unreconstructed("GEOM_TEXT GLYPH GET (Fonts::getHaveGlyphIndex of the loaded font)");
        });
    t.add("PROPERTY", "RESET", 0x0049F3F0, "", "GEOM_TEXT::reset_text_property: every per-character property back to its default, the list emptied",
          [](SceneEditor::Impl&, T& g, const Record&) {
              g.properties.clear();
              return std::string();
          });
    t.add("TEXT", "GET", 0x004A23E0, "", "answers the text", [](SceneEditor::Impl&, T& g, const Record&) { return g.text; });
    {
        // GEOM_TEXT::set_text 0049EAC0: a text that does not end in a line feed gets one (an empty text becomes a lone line feed)
        auto& op = t.add("TEXT", "SET", 0x0049EAC0, "<text>", "text = the argument text, a line feed appended when it does not end in one", [](SceneEditor::Impl&, T& g, const Record& a) {
            g.text = with_line_feed(a[0]);
            return std::string();
        });
        op.emit = [](const T& g) -> std::optional<std::string> { return g.text; };
    }
    // GUI_TEXT / TEXT_FROM_GUI (the Text editor's text field): GET answers GEOM_TEXT::get_text_for_gui 0049EBB0 (the text; with an active clock the inserted clock text is cut out,
    // which depends on the run time flag clock_is_inserted: not reconstructed); SET is set_text, then init_props 004A1FB0, which resizes the per character properties to the length of the
    // right trimmed text (an empty list stays empty; a list that has to grow or shrink needs OTC_String::rtrim and the dynamic array's growth: not reconstructed)
    for (const char* word : {"GUI_TEXT", "TEXT_FROM_GUI"}) {
        t.add(word, "GET", 0x0049EBB0, "", "the text (get_text_for_gui)", [](SceneEditor::Impl&, T& g, const Record&) -> std::string {
            if (g.clock_active) throw Unreconstructed("GEOM_TEXT GUI_TEXT GET of a text with an active clock (get_text_for_gui cuts the inserted clock text; clock_is_inserted is run time state)");
            return g.text;
        });
        t.add(word, "SET", 0x004A23E0, "<text>", "set_text + init_props", [](SceneEditor::Impl&, T& g, const Record& a) -> std::string {
            if (!g.properties.empty()) throw Unreconstructed("GEOM_TEXT GUI_TEXT SET of a text with per character properties (GEOM_TEXT::init_props: OTC_String::rtrim, dynamic array growth)");
            g.text = with_line_feed(a[0]);
            return std::string();
        });
    }
    // TBOX*SHOW: the run time flag box_show (drawn text box); the editor sets it while its BOX tab is shown. Not saved and not part of an undo step.
    t.add("TBOX*SHOW", "GET", 0x004A23E0, "", "box_show (run time)", [](SceneEditor::Impl& m, T&, const Record&) { return std::string(m.text_box_show[m.command_container] ? "1" : "0"); });
    t.add("TBOX*SHOW", "SET", 0x004A23E0, "<int>", "box_show = atoi != 0 (run time)", [](SceneEditor::Impl& m, T&, const Record& a) {
        m.text_box_show[m.command_container] = c_atoi(a[0]) != 0;
        return std::string();
    });
    // SELECTION SET NONE | <begin> <end> and CURSORPOS SET: the selection and cursor of the text field mirrored into the render window (run time state of the original, converted with
    // convert_gui_position, which needs the text layout); accepted without an effect on the document, nothing is drawn for them here
    t.add("SELECTION", "SET", 0x004A23E0, "NONE|<begin> <end>", "selection_begin / selection_end (run time, not modelled)", [](SceneEditor::Impl&, T&, const Record& a) {
        if (a[0] != "NONE" && a.num_fields() < 2) throw CommandError("Location SELECTION SET needs 'begin' and 'end' as arguments");
        return std::string();
    });
    t.add("CURSORPOS", "SET", 0x004A23E0, "<position>", "cursor_pos_in_gui / cursor_line_no (run time, not modelled)", [](SceneEditor::Impl&, T&, const Record&) { return std::string(); });
    t.add("FONT", "GET", 0x004A23E0, "", "answers the font's global location, or an empty answer", [](SceneEditor::Impl&, T& g, const Record&) { return g.font ? *g.font : std::string(); });
    {
        auto& op = t.add("FONT", "SET", 0x004A23E0, "<font location>", "font = the pool font at the location (stored as the location text)", [](SceneEditor::Impl&, T& g, const Record& a) {
            if (a[0].empty()) throw CommandError("invalid font location");
            g.font = a[0];
            return std::string();
        });
        op.emit = [](const T& g) -> std::optional<std::string> { return g.font; };
    }
    // DROP_SHADOW (toggle) and its members; GEOM_TEXT::set_drop_shadow* 0049E7E0..0049E890 clamp the values
    add_int<T>(t, "DROP_SHADOW", 0x004A23E0, "drop_shadow", [](const T& g) { return std::int64_t(g.drop_shadow ? 1 : 0); }, [](T& g, int v) { g.drop_shadow = Flag(v != 0); });
    add_real<T>(t, "DROP_SHADOW*DIRECTION", 0x0049E800, "drop_shadow_direction, clamped to 0..360", [](const T& g) { return g.drop_shadow_direction; },
                [](T& g, double v) { const float f = static_cast<float>(v); g.drop_shadow_direction = (f > 360.0f) ? 360.0f : (f < 0.0f) ? 0.0f : f; });
    add_real<T>(t, "DROP_SHADOW*DISTANCE", 0x0049E840, "drop_shadow_distance, clamped to 0..100", [](const T& g) { return g.drop_shadow_distance; },
                [](T& g, double v) { const float f = static_cast<float>(v); g.drop_shadow_distance = (f > 100.0f) ? 100.0f : (f < 0.0f) ? 0.0f : f; });
    add_real<T>(t, "DROP_SHADOW*Z_OFFSET", 0x0049E890, "drop_shadow_z_offset, clamped to -50..50", [](const T& g) { return g.drop_shadow_z_offset; },
                [](T& g, double v) { const float f = static_cast<float>(v); g.drop_shadow_z_offset = (f > 50.0f) ? 50.0f : (f < -50.0f) ? -50.0f : f; });
    add_int<T>(t, "DROP_SHADOW*SOFT_SHADOW", 0x004A23E0, "use_soft_shadow", [](const T& g) { return std::int64_t(g.use_soft_shadow ? 1 : 0); }, [](T& g, int v) { g.use_soft_shadow = Flag(v != 0); });
    add_int<T>(t, "DROP_SHADOW*SOFT_SHADOW_LEVEL", 0x004A23E0, "soft_shadow_level (0..4)", [](const T& g) { return std::int64_t(g.soft_shadow_level); }, [](T& g, int v) {
        if (static_cast<unsigned>(v) > 4) throw CommandError("command SET needs argument 0 to 4");
        g.soft_shadow_level = static_cast<std::uint32_t>(v);
    });
    // GEOM_TEXT::_command 004A23E0 switches on S4L of the first field; the keys below are every four-character immediate of the function (its S4L keys) and the first four characters of every
    // word it compares whole (a superset of its first-field words), together with the four-character immediates of GEOMETRY::command 004B1810, which handles before it hands the location to its
    // data object (TYPE, TREE, POOL_LOCATION, SHADING, NAME, LOD, FACE, ANIMATION, DETAIL). For any other word _command returns 0 and GEOMETRY::command answers
    // "unknown command <verb>"
    t.native_words({"ACTI", "ADD", "ALPH", "ANGL", "ANIM", "ANYC", "BBOX", "BOTT", "Back", "CENT", "CHAR", "CLOC", "CLOS", "COLO", "CONT", "COUN", "CURS", "DEPE",
                    "DETA", "DIRE", "DIST", "DOWN", "DROP", "Dele", "FACE", "FIRS", "FIXE", "FONT", "FORM", "GENE", "GLYP", "GUI_", "HEIG", "HIGH", "IME_", "INIT",
                    "KERN", "LEFT", "LINE", "LOD", "LOOP", "MATE", "MAXT", "MINT", "NAME", "NONE", "NORM", "OBJE", "OFFS", "OLD_", "OPEN", "ORIE", "POOL", "POSI",
                    "PROP", "QUAL", "REBU", "RESE", "RIGH", "ROTA", "SCAL", "SELE", "SHAD", "SHAR", "SHOW", "SOFT", "STAR", "STAT", "STOP", "STYL", "SYNC", "TBOX",
                    "TEXT", "TOP", "TOP_", "TREE", "TYPE", "UPDA", "USEF", "USE_", "VERT", "WIDT", "WORD", "Z_OF"},
                   [](const std::string& verb) { return "unknown command " + verb; }, true);
    return t;
}

}  // namespace

const Table<GeomText>& geom_text_table() {
    static const Table<GeomText> table = build();
    return table;
}

}  // namespace videlicet::scene_edit
