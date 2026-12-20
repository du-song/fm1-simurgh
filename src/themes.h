// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

enum { DRONE, SONG, HARP, BELLS, ROAM, STYLES };
static const char *const styles[]={"DRONE","SONG","HARP","BELLS","ROAM"};

// One quoted group per bar, one character per eighth note. A dot lets
// the previous sound ring. 1–7 index the valley scale, 8 and 9 take the
// first two degrees an octave up. Each eight-bar tune has two interlocking
// four-bar parts so its accompaniment can also be played as the lead.
typedef struct {
    uint8_t beats,tempo,colour;
    const char *song,*harp,*bells;
} Theme;
static const Theme themes[]={
    // Quest — three steps up, then two pairs crossing the lake.
    [QUEST]={7,97,24,
        "1234.5." "4..3.2." "1234.6." "5..4..."
        "2345.7." "6..5.4." "3.24.3." "2..1...",
        "1.348.5" "4.132.4" "1348.64" "5.34.21",
        "1...4.8" "..4..2." "1....6." "..8.4.."},
    // Love — a lilting six followed by a falling answer.
    [LOVE]={6,81,7,
        "5..43." "2.31.." "4..32." "3...23"
        "5..76." "4.35.." "3.21.2" "1.....",
        "15832." "1.32.3" "248.32" "138.23",
        "5.8..3" "1...3." "4...2." "3..8.."},
    // Knowledge — a repeated question, answered one step higher.
    [KNOWLEDGE]={5,133,33,
        "1.143" "2..12" "2.254" "3..23"
        "3.365" "4.543" "2.241" "1....",
        "141.3" "2.412" "252.4" "3.643",
        "1..4." ".8..1" "2..5." ".9..3"},
    // Detachment — long open intervals separated by quiet, then a semitone.
    [DETACHMENT]={9,68,15,
        "4....1..." ".21......" "5....4..." "3.....21."
        "6....4..." ".54......" "3..4..21." "1........",
        "1..4..8.." ".21...4.." "5..3.14.." "3..1...21",
        "4..8..1.." "..1...4.." "5....4..." "3...8..1."},
    // Unity — the second half of each pair turns the first back on itself.
    [UNITY]={8,108,18,
        "1.34..54" "3.21..34" "5.46..54" "3.24...."
        "6.54..34" "5.64..32" "1.34..32" "1.......",
        "1.348.54" "3.218.34" "5.468.54" "3.241.4.",
        "1...8.5." ".3..1..." "5..6..4." ".3...8.."},
    // Wonder — glints in 3+3+3+2, circling the raised fourth.
    [WONDER]={11,147,38,
        "1.54..72.3." "4.15..4..2." "3.74..51.2." "4..3..2.1.."
        "5.24..73.4." "6.35..4..2." "1.54..32.4." "5..4..1....",
        "1854.279.31" "4.15.84.32." "3.74.851.29" "4.13.82.1..",
        "1..4..7...9" "4...8....2." "3.....5..2." "4..3....1.."},
    // Vanishing — octave echoes lose a note on each return.
    [VANISHING]={4,53,5,
        "5321" "...." "3.21" "...."
        "2..1" "...." "1..." "....",
        "135." "2.1." "3..2" "1...",
        "5..." "..1." "3..." ".1.."}
};

static int degree_at(const Theme *theme,int style,int pos)
{
    if (style!=SONG) pos%=4*theme->beats;
    const char *line=style==SONG ? theme->song : style==HARP ? theme->harp : theme->bells;
    return line[pos]=='.' ? 0 : line[pos]-'0';
}
