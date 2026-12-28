%% title: The accents walk
%% instructions: All the sixteenth notes are on the snare, only the accents (>) make the music: 3 + 3 + 3 + 3 + 2 + 2. The other notes stay very low, near the head. In the variation the accents move to the floor tom. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 4 { \oneVoice \stemUp sn16-> sn sn sn-> sn sn sn-> sn sn sn-> sn sn sn-> sn sn-> sn \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16-> sn sn sn-> sn sn sn-> sn sn sn-> sn sn sn-> sn sn-> sn \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp tomfl16-> sn sn tomfl-> sn sn tomfl-> sn sn tomfl-> sn sn tomfl-> sn <sn tomfl>8-> \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp tomfl16-> sn sn tomfl-> sn sn tomfl-> sn sn tomfl-> sn sn tomfl-> sn <sn tomfl>8-> \voiceOne | } cymc1 |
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
