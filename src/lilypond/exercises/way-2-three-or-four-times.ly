%% title: Three times, four times
%% instructions: The number above the last bar is the number of times in all: x 3 is once, and twice again. Count the passages while you play: 1 2 3 4, 2 2 3 4, 3 2 3 4. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80
    \repeat volta 3 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 3" } \repeat volta 4 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \textEndMark "x 4" } \repeat volta 3 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | cymc4 <cymc sn> cymc <cymc sn> | \textEndMark "x 3" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 3 { bd4 s bd s | } \repeat volta 4 { bd4 s bd s | } \repeat volta 3 { bd4 s bd s | bd4 s bd s | }
    }
  >>
  \layout { }
}
