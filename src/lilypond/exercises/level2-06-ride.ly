%% title: From the hi-hat to the ride
%% instructions: The verse is on the hi-hat, the chorus on the ride: the pattern of the hand is the same. Turn the shoulder, do not only stretch the arm. The first hit of each part is the difficult one. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75
    \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 4" } \repeat volta 2 { cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | } hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | \break
    \repeat volta 2 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | cymr8 cymr <cymr sn> cymr cymr cymr <cymr sn> cymr | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd4 s bd8 bd s4 | } \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | } bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    \repeat volta 2 { bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | }
    }
  >>
  \layout { }
}
