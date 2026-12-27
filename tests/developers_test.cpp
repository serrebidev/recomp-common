// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// The Library's Developer filter: a game's developers, and which of them get a pill (launcher/src/developers.h).
#include "developers.h"

#include <cstdio>

using recomp::developers::PillsFor;
using recomp::developers::Split;
using Names = std::vector<std::string>;

static int failures = 0;
static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("developers_test: %s\n", what);
        failures++;
    }
}

int main() {
    check(Split("").empty(), "no developer");
    check(Split("Cave") == Names{"Cave"}, "one developer");
    check(Split("Raizing||Eighting||Raizing") == Names{"Raizing", "Eighting"}, "two developers, each once");

    const auto mixed = PillsFor({"Psikyo", "Raizing||Eighting", "eXample", "Eighting", "Psikyo", "eXample", "Kaneko", ""});
    check(mixed.names == Names{"Eighting", "eXample", "Psikyo"}, "pills for those of two games or more, A to Z");
    check(mixed.other, "Other for the rest");

    const auto all = PillsFor({"Cave", "Cave", "Psikyo", "Psikyo||Raizing"});
    check(all.names == Names{"Cave", "Psikyo"} && !all.other, "no Other when every game has a pill");
    check(PillsFor({"Capcom", "Capcom", "Cave"}).names == Names{"Capcom"} && PillsFor({"Capcom", "Capcom", "Cave"}).other, "one pill and Other");
    check(PillsFor({"Capcom", "Capcom", "Capcom||Arika"}).names.empty(), "nothing to choose: all by one developer");
    check(PillsFor({"Capcom", "Cave"}).names.empty() && !PillsFor({"Capcom", "Cave"}).other, "nothing to choose: one game each");
    check(PillsFor({}).names.empty(), "no games");
    if (!failures) {
        std::printf("developers_test: all as it should be\n");
    }
    return failures ? 1 : 0;
}
