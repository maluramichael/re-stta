// Tabellen der Exe für das Skript C3M6 (Entscheidung 13.1, docs/engine/architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand, Basis 0x400000. Datentest: tests/mission/test_c3m6.cpp gegen die Exe.
// Dialoge 0x57a1f0 bis 0x57a220; Sequenzpfade 0x57a41c, 0x57a3fc, 0x57a3dc, 0x57a3bc, 0x57a39c; Soldaten: Lagen
// 0x57a070, Richtungen 0x57a100, Typen 0x57a190, Waffen 0x57a1c0; Tanker und Punkte als Sofortwerte (0x4e5190,
// 0x4e3ee0); Konstante 0x55c344.
#include "mission/scripts/c3m6.h"

namespace restta::mission::scripts {

namespace {

constexpr std::array<ChapterDialogue, kC3m6DialogueCount> kDialogues = {{
    {0x57a1f0, {0x07, 0x176, 0x385, -1, -1, 0}, 1},
    {0x57a208, {0x07, 0x177, 0x385, -1, -1, 0}, 1},
    {0x57a220, {0x0e, 0x178, 0x38c, -1, -1, 0}, 1},
}};

constexpr std::array<ChapterSequence, kC3m6SequenceCount> kSequences = {{
    {0x57a41c, "Export/SSE/c3m6/c3m6_Drop.SSE", true},
    {0x57a3fc, "Export/SSE/c3m6/c3m6_ss1.SSE", true},
    {0x57a3dc, "Export/SSE/c3m6/c3m6_ss2.SSE", true},
    {0x57a3bc, "Export/SSE/c3m6/c3m6_ss3.SSE", true},
    {0x57a39c, "Export/SSE/c3m6/c3m6_ss5.SSE", true},
}};

constexpr std::array<C3m6Soldier, kC3m6Soldiers> kSoldiers = {{
    {0x5e,
     0xb3,
     {1046.6766357421875f, 128.69375610351562f, 61.9183349609375f},
     {0.1663309931755066f, 0.9860699772834778f, 0}},
    {0x7a,
     0x9d,
     {1077.1961669921875f, 127.43547058105469f, 61.91790008544922f},
     {0.9001320004463196f, 0.43561801314353943f, 0}},
    {0x7b,
     0xbf,
     {1059.1087646484375f, 128.39785766601562f, 61.91975402832031f},
     {0.667398989200592f, 0.744700014591217f, 0}},
    {0x7b,
     0x9d,
     {1054.4874267578125f, 88.12054443359375f, 61.92206954956055f},
     {0.421766996383667f, -0.9067040085792542f, 0}},
    {0x7b,
     0xb3,
     {1076.552734375f, 87.88582611083984f, 61.91796112060547f},
     {0.8147640228271484f, -0.5797929763793945f, 0}},
    {0x7a,
     0xb3,
     {1065.9752197265625f, 116.85678100585938f, 58.23529052734375f},
     {0.9695730209350586f, 0.2448039948940277f, 0}},
    {0x7b,
     0xb3,
     {1077.6798095703125f, 101.04435729980469f, 61.920406341552734f},
     {0.9577299952507019f, -0.28766700625419617f, 0}},
    {0x7a,
     0xa8,
     {1033.51708984375f, 100.55288696289062f, 61.930973052978516f},
     {0.9950990080833435f, 0.09888499975204468f, 0}},
    {0x7a,
     0x9d,
     {1035.525146484375f, 88.26631927490234f, 61.94184875488281f},
     {0.9131159782409668f, -0.4077000021934509f, 0}},
    {0x7b,
     0xa6,
     {1049.224365234375f, 98.94414520263672f, 58.23529052734375f},
     {0.9999189972877502f, 0.012706000357866287f, 0}},
    {0x7a,
     0xb3,
     {1079.3616943359375f, 117.56877136230469f, 61.91975021362305f},
     {-0.29364699125289917f, -0.9559140205383301f, 0}},
    {0x7a,
     0xb3,
     {1064.0594482421875f, 106.23606872558594f, 58.23529052734375f},
     {-0.4965440034866333f, -0.868012011051178f, 0}},
}};

constexpr C3m6Values kValues = {
    {{{1120.4371337890625f, 124.0404052734375f, 56.705589294433594f},
      {1107.1922607421875f, 146.68118286132812f, 56.122520446777344f}}},
    {{{-0.8660100102424622f, -0.5000259876251221f, 0}, {-0.7126349806785583f, -0.7015349864959717f, 0}}},
    {1058.199951171875f, 109.69999694824219f, 58.20000076293945f},
    {1087.800048828125f, 108.80000305175781f, 58.20000076293945f},
    0x15,
    0xd,
    0x19,
    0x36b,
    0x36c,
    0x372,
    5000,
    600.0f,
    0x1c,
    7,
    5.0f,
};

}  // namespace

std::span<const ChapterDialogue> c3m6_dialogues() {
    return kDialogues;
}
std::span<const ChapterSequence> c3m6_sequences() {
    return kSequences;
}
std::span<const C3m6Soldier> c3m6_soldiers() {
    return kSoldiers;
}
const C3m6Values& c3m6_values() {
    return kValues;
}

}  // namespace restta::mission::scripts
