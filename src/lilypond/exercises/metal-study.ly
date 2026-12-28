%% title: Study: metal song
%% instructions: Double bass, gallop, breakdown and blast beat in the same song. Work on each change alone: the last measure of a part and the first one of the next part. Double pedal needed. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    cymc4 <cymc sn> cymc <cymc sn> | cymr4 <cymr sn> cymr <cymr sn> | \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \break
    cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | \oneVoice \stemUp <sn tomfl>8 sn16 sn <sn tomfl>8 sn16 sn <sn tomfl>8 <sn tomfl> <sn tomfl>4 \voiceOne | \repeat volta 4 { cymc4 cymc <cymc sn> cymc | \textEndMark "x 4" } \break
    \repeat volta 2 { cymr16 sn cymr sn cymr16 sn cymr sn cymr16 sn cymr sn cymr16 sn cymr sn | } cymc4 <cymc sn> cymc <cymc sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    \oneVoice \stemUp sn16 sn tomfl tomfl sn sn tomfl tomfl sn sn sn sn <sn tomfl>4 \voiceOne | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | \repeat volta 2 { bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda | }
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | s1 | \repeat volta 4 { bd8. bd16 s8 bd s4 bd8 bd | }
    \repeat volta 2 { bd8 bd bd bd bd bd bd bd | } bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    s1 | bd1 |
    }
  >>
  \layout { }
}
