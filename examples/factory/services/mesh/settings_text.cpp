#include "settings_text.h"

#include <algorithm>

namespace mesh {

static constexpr char LONG_NAME[] = "\"long_name\"", SHORT_NAME[] = "\"short_name\"", SILENT[] = "\"silent\"",
                      KEEP_LISTENING[] = "\"keep_listening\"", SPACE[] = " \t\r\n";

static void append_quoted(std::string &text, const char *name)
{
    text += '"';
    for (; *name; name++) {
        if (*name == '"' || *name == '\\') text += '\\';
        text += *name;
    }
    text += '"';
}

std::string settings_text(const Settings &settings)
{
    std::string text = std::string("{") + SILENT + (settings.presence == Presence::Silent ? ":true," : ":false,");
    text += std::string(KEEP_LISTENING) + (settings.listening == Listening::Always ? ":true," : ":false,") + LONG_NAME + ":";
    append_quoted(text, settings.names.long_name);
    text += std::string(",") + SHORT_NAME + ":";
    append_quoted(text, settings.names.short_name);
    return text + "}\n";
}

/* From behind the opening quote. "": there is no closing one. */
static std::string unquoted(std::string_view text)
{
    std::string name;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '"') return name;
        if (text[i] == '\\' && i + 1 < text.size()) i++;
        name += text[i];
    }
    return {};
}

static std::string_view without_space(std::string_view text)
{
    return text.substr(std::min(text.find_first_not_of(SPACE), text.size()));
}

/* From where the value begins. "": there is none. A name may be the same word as a key, but no colon comes after it. */
static std::string_view behind(std::string_view text, std::string_view key)
{
    for (size_t at; (at = text.find(key)) != std::string_view::npos;) {
        text = without_space(text.substr(at + key.size()));
        if (!text.empty() && text.front() == ':') return without_space(text.substr(1));
    }
    return {};
}

static std::string string_of(std::string_view text, std::string_view key)
{
    const std::string_view value = behind(text, key);
    return !value.empty() && value.front() == '"' ? unquoted(value.substr(1)) : std::string();
}

static bool is_whole(std::string_view text)
{
    const size_t end = text.find_last_not_of(SPACE);
    return end != std::string_view::npos && text[end] == '}' && without_space(text).front() == '{';
}

static Presence presence_in(std::string_view text)
{
    const std::string_view silent = behind(text, SILENT);
    const bool is_announced = silent.empty() ? is_whole(text) : silent.substr(0, 5) == "false";
    return is_announced ? Presence::Announced : Presence::Silent;
}

static Listening listening_in(std::string_view text)
{
    return behind(text, KEEP_LISTENING).substr(0, 4) == "true" ? Listening::Always : Listening::WhileOpen;
}

std::optional<Listening> listening_in(const TextFile &settings_file)
{
    std::string text;
    if (settings_file.read(text)) return listening_in(text);
    return settings_file.exists() ? std::nullopt : std::optional(Listening::WhileOpen);
}

Settings settings_in_text(std::string_view text, NodeNumber number)
{
    return { names_from(string_of(text, LONG_NAME).c_str(), string_of(text, SHORT_NAME).c_str(), number),
             presence_in(text), listening_in(text) };
}

}   // namespace mesh
