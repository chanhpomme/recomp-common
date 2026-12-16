// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "../launcher/src/online.cpp"
#include <cassert>
#include <iostream>

int main() {
    const auto matches = launcher::Matches(R"({"matches":[{"game":"example","code":"ABC234","name":"Host","watching":true},{"game":"example","code":"DEF567","name":"Other","watching":false}]})");
    assert(matches.size() == 2);
    assert(matches[0].watching && !matches[1].watching);
    const auto old = launcher::Matches(R"({"matches":[{"code":"ABC234","name":"Old server"}]})");
    assert(old.size() == 1 && !old[0].watching && old[0].ping == -1);
    const auto pinged = launcher::Matches(R"({"matches":[{"game":"example","code":"ABC234","name":"Near","ping":23},{"game":"example","code":"DEF567","name":"Far","waiting":5,"ping":0}]})");
    assert(pinged.size() == 2 && pinged[0].ping == 23 && pinged[1].ping == 0 && pinged[1].waiting == 5);
    const std::string room = R"({"id":"me","players":[{"id":"a","name":"Same","games":["x"],"version":"2.2.0"},{"id":"b","name":"Old service","games":[]}],"invitations":[],"others":[{"id":"c","name":"Behind","games":["x","y"],"country":"FR","version":"2.1.0"}]})";
    const auto same = launcher::Players(room, "players"), others = launcher::Players(room, "others");
    assert(same.size() == 2 && same[0].version == "2.2.0" && same[1].version.empty());
    assert(others.size() == 1 && others[0].name == "Behind" && others[0].version == "2.1.0" && others[0].country == "FR" && others[0].games.size() == 2);
    assert(launcher::Players(R"({"players":[],"invitations":[]})", "others").empty());
    const auto near = launcher::Players(R"({"players":[{"id":"a","name":"Near","games":[],"ping":31},{"id":"b","name":"Unplaced","games":[]}],"invitations":[]})", "players");
    assert(near.size() == 2 && near[0].ping == 31 && near[1].ping == -1 && same[0].ping == -1);
    const auto invitations = launcher::Invitations(R"({"players":[],"invitations":[{"code":"ABC234","from":"a","name":"Host","game":"x","title":"X","version":"2.2.0","set":"FT3"},{"code":"DEF567","from":"b","name":"Older","game":"x","title":"X","version":"2.2.0"}]})");
    assert(invitations.size() == 2 && invitations[0].set == "FT3" && invitations[1].set.empty() && invitations[1].from == "b");
    const auto asking = launcher::Players(R"({"players":[{"id":"a","name":"Taker","games":[],"asks":true,"away":true},{"id":"b","name":"Busy","games":[],"asks":true,"busy":true},{"id":"c","name":"Old","games":[]}],"invitations":[]})", "players");
    assert(asking.size() == 3 && asking[0].asks && asking[0].away && !asking[0].busy && asking[1].busy && !asking[1].away && !asking[2].asks);
    const auto asks = launcher::Invitations(R"({"players":[],"invitations":[{"code":"ask:a1b2c3d4e5f6","from":"a1b2c3d4e5f6","name":"Asker","game":"x","title":"X","version":"2.2.0","ask":true}],"ask":{"to":"b","game":"x","state":"waiting"}})");
    assert(asks.size() == 1 && asks[0].ask && !invitations[0].ask);
    std::cout << "ok: challenges: who takes them, who is away or busy, and a challenge among the invitations\n";
    std::cout << "ok: an invitation's set is read, and one from an older service says none\n";
    std::cout << "ok: the waiting room's players with their versions, those on another apart\n";
    std::cout << "ok: a waiting room player's ping is read, and one without it says none (-1)\n";
    std::cout << "ok: a listing's ping is read, and one without it says none (-1)\n";
    std::cout << "ok: running matches offer Watch; waiting and older listings remain Join\n";
}
