#pragma once
#include "videlicet/runtime.hpp"
namespace videlicet::render {
struct Font;
// Diagnostic-frame execution of recovered TFxAlpha branches, in serialized
// plugin order. Does not mutate authored text or implement callback caching.
std::vector<scene::Container::TextState::CharacterProperties>
text_effect_properties(const runtime::Instance& instance,std::size_t container,const Font* font=nullptr);
// TextFxWrite.evp (no PDB) PLUGIN_EXEC_PER_FIELD 10002BA0 over the shared TextFX progression 10001FA0 and the
// per-character writer 10001A80: the text a same-container TFxWrite currently writes into the container, or
// nullopt when the container has none. Count/Random characters in the middle of a write depend on CRT rand() and
// on hold counters carried between fields; each field here starts with zero counters, so only those transient
// characters (never the finished text) can differ from a live engine.
std::optional<std::string> text_write_output(const runtime::Instance& instance,std::size_t container);
// Text as the layout sees it: the TFxWrite output when present, otherwise the container's own text.
std::string effective_text(const runtime::Instance& instance,std::size_t container);
}
