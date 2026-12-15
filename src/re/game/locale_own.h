// Eigene Menütexte für die Zeilen 1004 bis 1077, die in der englischen CD-Datei LocaleData.eng fehlen (#4031).
// Der Nachbau liefert keine Texte aus dem Spiel mit: Die Formulierungen sind eigene, nur die Platzhalter
// (%s, %d) stehen an der Stelle, an der das Spiel sie füllt (getestet in tests/tests.cpp).
#pragma once

namespace re {

constexpr int kOwnLocaleFirst = 1004;
constexpr int kOwnLocaleCount = 74;

inline constexpr const char* kOwnLocale[kOwnLocaleCount] = {
    "Store platoon",                         // 1004
    "New rank: %s!",                         // 1005 %s
    "Lieutenant used: %d %s",                // 1006 %d %s
    "Lieutenant %s, good to see you.",       // 1007 %s
    "Video",                                 // 1008
    "Texture detail",                        // 1009
    "Colour bits",                           // 1010
    "%d-bit",                                // 1011 %d
    "Texture bits",                          // 1012
    "Terrain detail",                        // 1013
    "Particle detail",                       // 1014
    "Surface detail",                        // 1015
    "Audio",                                 // 1016
    "Hardware sound",                        // 1017
    "Yes",                                   // 1018
    "No",                                    // 1019
    "Audio quality",                         // 1020
    "Effects volume",                        // 1021
    "Music level",                           // 1022
    "Speech volume",                         // 1023
    "Low",                                   // 1024
    "Mid",                                   // 1025
    "High",                                  // 1026
    "Nothing required.",                     // 1027
    " Carrying a %s as main weapon.",        // 1028 %s
    "Drag a trooper into this empty slot.",  // 1029
    "Sanctuary Officer Academy",             // 1030
    "Choose training",                       // 1031
    "Rank:",                                 // 1032
    "Grade:",                                // 1033
    "Kills:",                                // 1034
    "Drops:",                                // 1035
    "Experience:",                           // 1036
    "STR:",                                  // 1037
    "ACC:",                                  // 1038
    "RNG:",                                  // 1039
    "HP:",                                   // 1040
    "SPD:",                                  // 1041
    "PSI:",                                  // 1042
    "ARM:",                                  // 1043
    "Heading back to HQ...",                 // 1044
    "Joining the drop bay queue...",         // 1045
    "Emptying the drop bay...",              // 1046
    "Drop bay empty!",                       // 1047
    "Venting the atmosphere...",             // 1048
    "Atmosphere vented!",                    // 1049
    "Checking the flight path...",           // 1050
    "Flight path OK!",                       // 1051
    "Opening the drop bay doors...",         // 1052
    "Ready to launch...",                    // 1053
    "Move out!",                             // 1054
    "Auto pick",                             // 1055
    "Strike squad",                          // 1056
    "Trooper figures",                       // 1057
    "Upgrades",                              // 1058
    "Mission brief",                         // 1059
    "Mission report",                        // 1060
    "Retry",                                 // 1061
    "Retries",                               // 1062
    "Trooper gear",                          // 1063
    "Trooper file",                          // 1064
    "Stored!",                               // 1065
    "Please wait...",                        // 1066
    "No name",                               // 1067
    "Empty",                                 // 1068
    "Free slot",                             // 1069
    "%s / %s: reached mission %s.",          // 1070 %s %s %s
    "Pick a lieutenant",                     // 1071
    "Type a lieutenant name",                // 1072
    "Pick a platoon badge",                  // 1073
    "Type a platoon name",                   // 1074
    "Needed items",                          // 1075
    "Sector",                                // 1076
    "Xenograph",                             // 1077
};

// Eigener Text der Zeile, nullptr außerhalb von 1004 bis 1077.
inline const char* own_locale(int line) {
    const int i = line - kOwnLocaleFirst;
    return i >= 0 && i < kOwnLocaleCount ? kOwnLocale[i] : nullptr;
}

}  // namespace re
