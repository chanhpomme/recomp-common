// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// The maintainer's messages (launcher/src/messages.h): which are for this launcher, what is left out, and the file
// read as a player's launcher reads it (a file:// URL, through the system's curl).
#include "messages.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

using launcher::Message;
using launcher::Messages;

static int failures = 0;
#define CHECK(x)                                                                 \
    do {                                                                         \
        if (!(x)) {                                                              \
            std::fprintf(stderr, "%s:%d: FAILED: %s\n", __FILE__, __LINE__, #x); \
            failures++;                                                          \
        }                                                                        \
    } while (0)

// The ids of `messages` (the array's inside) shown to mygame 1.2.0 on macOS on 2026-12-13
static std::string shown(const std::string& messages) {
    std::string ids;
    for (const Message& one : Messages::parse("{\"messages\": [" + messages + "]}", "mygame", "1.2.0", "macos", "2026-12-13")) {
        ids += one.id + " ";
    }
    return ids;
}

int main() {
    CHECK(shown(R"({"id": "a", "title": "A"}, {"id": "b", "title": "B", "text": "b"})") == "a b ");
    // For whom
    CHECK(shown(R"({"id": "a", "title": "A", "for": ["mygame", "other"]}, {"id": "b", "title": "B", "for": ["other"]})") == "a ");
    CHECK(shown(R"({"id": "a", "title": "A", "platforms": ["macos"]}, {"id": "b", "title": "B", "platforms": ["android"]})") == "a ");
    CHECK(shown(R"({"id": "a", "title": "A", "below": "1.3.0"}, {"id": "b", "title": "B", "below": "1.2.0"})") == "a ");
    CHECK(shown(R"({"id": "a", "title": "A", "until": "2026-12-13"}, {"id": "b", "title": "B", "until": "2026-12-12"})") == "a ");
    // Left out: no id, an id that can't be a key, no title, an id twice, a text too long
    CHECK(shown(R"({"title": "A"}, {"id": "a=b", "title": "A"}, {"id": "a]", "title": "A"}, {"id": "a"}, {"id": "c", "title": "C"}, {"id": "c", "title": "D"})") == "c ");
    CHECK(shown(R"({"id": "a", "title": "A", "text": ")" + std::string(1001, 'x') + "\"}") == "");
    // A field of a later launcher's is passed over
    CHECK(shown(R"({"id": "a", "title": "A", "later": {"x": [1, 2]}, "n": 3})") == "a ");
    // Not a messages file
    CHECK(Messages::parse("", "mygame", "1", "macos", "2026-12-13").empty());
    CHECK(Messages::parse("404: Not Found", "mygame", "1", "macos", "2026-12-13").empty());
    CHECK(Messages::parse("[]", "mygame", "1", "macos", "2026-12-13").empty());

    const auto list = Messages::parse(R"({"messages": [
        {"id": "a", "title": "Hello", "text": "World", "link": "https://example.org/", "button": "Open", "es": {"title": "Hola"}},
        {"id": "b", "title": "B", "link": "file:///etc/passwd"}]})", "mygame", "1", "macos", "2026-12-13");
    CHECK(list.size() == 2);
    CHECK(list.size() == 2 && list[0].link == "https://example.org/" && list[1].link.empty());
    CHECK(list[0].in("es").title == "Hola" && list[0].in("es").text == "World" && list[0].in("es").button == "Open");
    CHECK(list[0].in("pt-BR").title == "Hello");

    // Read from a file; and one that isn't there says nothing
    const auto folder = std::filesystem::temp_directory_path() / "recomp-messages-test";
    std::filesystem::create_directories(folder);
    std::ofstream(folder / "messages.json") << R"({"messages": [{"id": "a", "title": "A"}]})";
    for (const bool there : {true, false}) {
        bool woken = false;
        {
            Messages messages("file://" + (folder / (there ? "messages.json" : "none.json")).generic_string(), "mygame", "1", "macos", [&] { woken = true; });
            CHECK(messages.list().empty());
            messages.load();
            for (int i = 0; i < 200 && messages.busy(); i++) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            CHECK(!messages.busy());
            CHECK(messages.list().size() == (there ? 1u : 0u));
        }
        CHECK(woken);
    }
    std::filesystem::remove_all(folder);

    if (failures == 0) {
        std::puts("messages_test: ok");
    }
    return failures != 0;
}
