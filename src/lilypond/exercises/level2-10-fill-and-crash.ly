%% title: Around the drums, then crash
%% instructions: The most famous fill: four hits on each drum, from the snare to the floor tom, then a crash. It teaches the way around the drums. The last hit is on the floor tom with the left hand: the right hand is already on its way to the crash. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 3 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \oneVoice \stemUp sn16 sn sn sn tomh tomh tomh tomh tomml tomml tomml tomml tomfl tomfl tomfl tomfl \voiceOne | \textEndMark "x 3" } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 3 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | s1 | } bd1 |
    }
  >>
  \layout { }
}
