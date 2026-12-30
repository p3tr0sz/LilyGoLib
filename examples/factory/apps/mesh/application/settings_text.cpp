#include "settings_text.h"

namespace mesh {

static constexpr char LONG_NAME[] = "\"long_name\"", SHORT_NAME[] = "\"short_name\"", SILENT[] = "\"silent\"", SPACE[] = " \t\r\n";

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
    std::string text = std::string("{") + LONG_NAME + ":";
    append_quoted(text, settings.names.long_name);
    text += std::string(",") + SHORT_NAME + ":";
    append_quoted(text, settings.names.short_name);
    if (settings.presence == Presence::Silent) text += std::string(",") + SILENT + ":true";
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

/* From where the value begins. "": there is none. */
static std::string_view behind(std::string_view text, std::string_view key)
{
    size_t at = text.find(key);
    if (at == std::string_view::npos) return {};
    at = text.find_first_not_of(SPACE, at + key.size());
    if (at == std::string_view::npos || text[at] != ':') return {};
    at = text.find_first_not_of(SPACE, at + 1);
    return at == std::string_view::npos ? std::string_view() : text.substr(at);
}

static std::string string_of(std::string_view text, std::string_view key)
{
    const std::string_view value = behind(text, key);
    return !value.empty() && value.front() == '"' ? unquoted(value.substr(1)) : std::string();
}

Settings settings_in_text(std::string_view text, NodeNumber number)
{
    const bool is_silent = behind(text, SILENT).substr(0, 4) == "true";
    return { names_from(string_of(text, LONG_NAME).c_str(), string_of(text, SHORT_NAME).c_str(), number),
             is_silent ? Presence::Silent : Presence::Announced };
}

}   // namespace mesh
