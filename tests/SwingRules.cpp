#include "../src/SwingRules.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

using namespace WRF::Swing;
static_assert(Scale(2, 0, .15f) == 1 && Scale(2, 3, 0) == 1);
static_assert(Scale(3, 3, .15f) == 1 && Scale(1, 2, .15f) == 1 / 1.3f);
static_assert(Scale(2, 10, .15f) == .5f && Scale(2, 2, -.1f) == 1);
static_assert(Matches("Animations/1HM/AttackA.hkx") && Matches("2hm\\attackstandingPower.HKX"));
static_assert(!Matches("1HM/AttackBlockBash.hkx") && !Matches("1HM/Idle.hkx"));
static_assert(!Matches("1HM/Injured/AttackStandingA.hkx") && !Matches("Ripper/AttackRipper.hkx"));
static_assert(!Matches("Pistol/AttackA.hkx") && Matches("AttackA.hkx") && Matches("AttackStandingPower"));

static_assert(!Matches("AttackBlockBash") && !Matches("AttackRipper.hkx") && !Matches("AttackA.hkx.bak"));
static_assert(Matches("AttackStandingB.hkx") && !Matches("PairedKill2HMBashKneeAndHead_AttackerLead.hkx"));

static_assert(Matches(R"(Animations\1HM\AttackStandingA.hkt)"));
static_assert(Matches("Animations/2HM/AttackA.HKT") && Matches("AttackStandingB.Hkt"));
static_assert(!Matches("AttackBlockBash.hkt") && !Matches("Idle.HKT") && !Matches("AttackA.hkt.bak"));

int main(int argc, char** argv)
{
    if (argc < 2) return 0;
    std::ifstream list(argv[1]);
    int first = 0, third = 0, pa = 0, excluded = 0;
    for (std::string name; std::getline(list, name);) {
        if (name.ends_with(".hkx")) {
            auto runtimeName = name;
            runtimeName.back() = 't';
            assert(Matches(runtimeName) == Matches(name));
        }
        if (!Matches(name)) {
            ++excluded;
            continue;
        }
        assert(name.find("Paired") == name.npos && name.find("Injured") == name.npos &&
               name.find("Bash") == name.npos && name.find("Ripper") == name.npos);
        if (name.find("PowerArmor") != name.npos) ++pa;
        else if (name.find("_1stPerson") != name.npos) ++first;
        else ++third;
    }
    std::cout << first << " first, " << third << " third, " << pa << " PA, " << excluded << " excluded\n";
    return first && third && excluded ? 0 : 1;
}
