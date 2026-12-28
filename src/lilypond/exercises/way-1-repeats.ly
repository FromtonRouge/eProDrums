%% title: Repeats in the middle
%% instructions: Three parts with three sounds: hi-hat, ride and crash. You hear at once when you are lost. Only the parts between the dots are played again. If there is no bar with the dots on its right, go back to the beginning. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \repeat volta 2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } \break
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd s | bd4 s bd s | \repeat volta 2 { bd4 s bd s | bd4 s bd s | }
    bd4 s bd s | bd4 s bd s | \repeat volta 2 { bd4 s bd s | bd4 s bd s | }
    }
  >>
  \layout { }
}
