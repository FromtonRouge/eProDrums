%% title: Three against four
%% instructions: Snare, tom, foot: a group of three notes over four sixteenth notes. The accent is each time on another place, and falls on the click again on the 4. Learn it slowly, it is worth it. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 4 { \oneVoice \stemUp sn16-> tomfl bd sn-> tomfl bd sn-> tomfl bd sn-> tomfl bd sn8 <sn tomfl> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16-> tomfl bd sn-> tomfl bd sn-> tomfl bd sn-> tomfl bd sn8 <sn tomfl> \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp sn16-> sn bd sn-> sn bd tomfl-> tomfl bd sn-> sn bd <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16-> sn bd sn-> sn bd tomfl-> tomfl bd sn-> sn bd <sn tomfl>4 \voiceOne | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | }
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | } bd1 |
    }
  >>
  \layout { }
}
