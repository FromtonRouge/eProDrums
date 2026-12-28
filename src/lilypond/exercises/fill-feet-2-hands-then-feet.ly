%% title: Two hands, two hits of the foot
%% instructions: Two hits with the hands, two with the foot, all with the same distance. The foot is often late: the four notes must be like four hits of the same hand. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 4 { \oneVoice \stemUp sn16 tomfl bd bd sn tomfl bd bd sn tomfl bd bd <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16 tomfl bd bd sn tomfl bd bd sn tomfl bd bd <sn tomfl>4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp sn16 sn bd bd tomfl tomfl bd bd sn sn bd bd <sn tomfl>4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16 sn bd bd tomfl tomfl bd bd sn sn bd bd <sn tomfl>4 \voiceOne | } cymc1 |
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
