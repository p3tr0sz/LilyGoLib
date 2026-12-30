#include "names_text.h"

namespace mesh {

static constexpr char LONG_NAME[] = "\"long_name\"", SHORT_NAME[] = "\"short_name\"", SPACE[] = " \t\r\n";

static void append_quoted(std::string &text, const char *name)
{
    text += '"';
    for (; *name; name++) {
        if (*name == '"' || *name == '\\') text += '\\';
        text += *name;
    }
    text += '"';
}

std::string names_text(const NodeNames &names)
{
    std::string text = std::string("{") + LONG_NAME + ":";
    append_quoted(text, names.long_name);
    text += std::string(",") + SHORT_NAME + ":";
    append_quoted(text, names.short_name);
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

static std::string value_of(std::string_view text, std::string_view key)
{
    size_t at = text.find(key);
    if (at == std::string_view::npos) return {};
    at = text.find_first_not_of(SPACE, at + key.size());
    if (at == std::string_view::npos || text[at] != ':') return {};
    at = text.find_first_not_of(SPACE, at + 1);
    if (at == std::string_view::npos || text[at] != '"') return {};
    return unquoted(text.substr(at + 1));
}

NodeNames names_in_text(std::string_view text, NodeNumber number)
{
    return names_from(value_of(text, LONG_NAME).c_str(), value_of(text, SHORT_NAME).c_str(), number);
}

}   // namespace mesh
