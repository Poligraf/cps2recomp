// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// Check the compiled catalogs, including the port's overrides of the launcher and menu.
#include "../port/i18n.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace {
using Catalog = std::map<std::string, std::string>;

// {} consumes the next argument. A translation may change their order with {1}, {2}, ...
std::vector<std::string> arguments(const std::string &text) {
    std::vector<std::string> result;
    int next = 1;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '{') {
            const size_t end = text.find('}', i);
            if (end == std::string::npos) return {"unclosed placeholder"};
            result.push_back(end == i + 1 ? std::to_string(next++) : text.substr(i + 1, end - i - 1));
            i = end;
        } else if (text[i] == '}') {
            return {"unexpected brace"};
        } else if (text[i] == '%') {
            result.push_back(text.substr(i, 2));
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

int errors = 0;
template <size_t N> Catalog read(const recomp::i18n::Entry (&entries)[N], const char *language) {
    Catalog catalog;
    for (const auto &entry : entries) {
        if (!*entry.translated || !catalog.emplace(entry.english, entry.translated).second ||
            arguments(entry.english) != arguments(entry.translated)) {
            std::fprintf(stderr, "%s: check translation of %s\n", language, entry.english);
            ++errors;
        }
    }
    return catalog;
}

void compare(const Catalog &a, const Catalog &b) {
    for (const auto &entry : a) {
        if (!b.count(entry.first)) {
            std::fprintf(stderr, "Missing translation: %s\n", entry.first.c_str());
            ++errors;
        }
    }
}
} // namespace

int main() {
    port::AddTranslations();
    const auto ko = read(port::kKorean, "ko");
    for (const auto &other : {read(port::kPortuguese, "pt-BR"), read(port::kSpanish, "es")}) {
        compare(ko, other);
        compare(other, ko);
    }
    const auto shared = read(recomp::i18n::kKorean, "ko");
    for (const auto &other : {read(recomp::i18n::kPortuguese, "pt-BR"), read(recomp::i18n::kSpanish, "es")}) {
        compare(shared, other);
        compare(other, shared);
    }
    recomp::i18n::SetLanguage("ko-KR");
    if (recomp::Tr(std::string("Save state")) != "상태 저장" || recomp::Tr(std::string("Frame data")) != "프레임 정보") {
        std::fprintf(stderr, "Expected both shared and game translations in Korean\n");
        ++errors;
    }
    return errors ? 1 : 0;
}
