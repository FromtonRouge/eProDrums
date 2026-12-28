%% title: Study: metal song
%% instructions: Double bass, gallop, breakdown and blast beat in the same song. Work on each change alone: the last measure of a part and the first one of the next part. Double pedal needed. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 80
    cymc4 <cymc sn> cymc <cymc sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymc4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | sn16 sn sn sn tomh tomh tomh tomh tomml tomml tomml tomml tomfl tomfl tomfl tomfl | \break
    cymc4 cymc <cymc sn> cymc | cymc4 cymc <cymc sn> cymc | \break
    cymc4 cymc <cymc sn> cymc | cymc4 cymc <cymc sn> cymc | \break
    cymr16 sn cymr sn cymr16 sn cymr sn cymr16 sn cymr sn cymr16 sn cymr sn  | cymr16 sn cymr sn cymr16 sn cymr sn cymr16 sn cymr sn cymr16 sn cymr sn  | \break
    cymc4 <cymc sn> cymc <cymc sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | sn16 sn sn sn tomh tomh tomh tomh tomml tomml tomml tomml tomfl tomfl tomfl tomfl | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda  | bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda  |
    bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda  | bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda bd8 bd16 bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | s1 |
    bd8. bd16 s8 bd s4 bd8 bd | bd8. bd16 s8 bd s4 bd8 bd |
    bd8. bd16 s8 bd s4 bd8 bd | bd8. bd16 s8 bd s4 bd8 bd |
    bd8 bd bd bd bd bd bd bd | bd8 bd bd bd bd bd bd bd |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | s1 | bd1 |
    }
  >>
  \layout { }
}
