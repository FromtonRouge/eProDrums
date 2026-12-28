%% title: First and second endings
%% instructions: The first time, play the measure under the 1, and go back. The second time, jump over it: play the measure under the 2 instead, and continue. The end of the part changes, not its beginning. In the last part the first ending is played twice: 1 and 2. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \alternative { \volta 1 { sn4 sn sn sn | } \volta 2 { tomfl4 tomfl tomfl tomfl | } } } \break
    \repeat volta 2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \alternative { \volta 1 { cymc4 <cymc sn> cymc <cymc sn> | } \volta 2 { \oneVoice \stemUp sn4 sn <sn tomfl> <sn tomfl> \voiceOne | } } } \break
    \repeat volta 3 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \alternative { \volta 1,2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \volta 3 { cymc4 <cymc sn> cymc <cymc sn> | } } }
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 s bd s | bd4 s bd s | bd4 s bd s | \alternative { \volta 1 { s1 | } \volta 2 { s1 | } } }
    \repeat volta 2 { bd4 s bd s | bd4 s bd s | \alternative { \volta 1 { bd4 s bd s | } \volta 2 { s1 | } } }
    \repeat volta 3 { bd4 s bd s | bd4 s bd s | \alternative { \volta 1,2 { bd4 s bd s | } \volta 3 { bd4 s bd s | } } }
    }
  >>
  \layout { }
}
