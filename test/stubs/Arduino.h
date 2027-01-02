// Just enough of Arduino to compile SettingsForm on a PC.
#pragma once
#include <algorithm>
#include <cstdlib>
#include <string>

class String
{
public:
    String(const char* text = "") : _text(text) {}
    String(const std::string& text) : _text(text) {}
    size_t length() const { return _text.size(); }
    bool isEmpty() const { return _text.empty(); }
    long toInt() const { return std::atol(_text.c_str()); }
    const char* c_str() const { return _text.c_str(); }
    void trim()
    {
        const auto first = _text.find_first_not_of(" \t\r\n");
        const auto last = _text.find_last_not_of(" \t\r\n");
        _text = first == std::string::npos ? "" : _text.substr(first, last - first + 1);
    }
    friend bool operator==(const String& a, const String& b) { return a._text == b._text; }
    friend bool operator!=(const String& a, const String& b) { return a._text != b._text; }
    friend String operator+(const String& a, const String& b) { return a._text + b._text; }

private:
    std::string _text;
};

template <class T> T constrain(T value, T low, T high)
{
    return std::min(std::max(value, low), high);
}
