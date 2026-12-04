#ifndef SRC_COMMON_JSON_TEXT
#define SRC_COMMON_JSON_TEXT

#include <cstdio>
#include <string>

// Quote a string for JSON output. Control characters are escaped, other bytes
// are copied as they are (phone names from the dongle are UTF-8).
inline std::string jsonQuote(const std::string &value)
{
    std::string out;
    out.reserve(value.size() + 2);
    out += '"';
    for (unsigned char c : value)
    {
        switch (c)
        {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            if (c < 0x20)
            {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                out += buf;
            }
            else
                out += static_cast<char>(c);
        }
    }
    out += '"';
    return out;
}

#endif /* SRC_COMMON_JSON_TEXT */
