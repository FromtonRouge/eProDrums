%% title: Metal: the thrash beat
%% instructions: The snare is between the clicks, after each bass drum. Play it first very slowly: bass drum and hi-hat, snare and hi-hat, and nothing else. Then the hi-hat only plays with the bass drum, to go faster. Goal: 90 % at 160 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 100
    \repeat volta 4 { hhc8 <hhc sn> hhc <hhc sn> hhc <hhc sn> hhc <hhc sn> | \textEndMark "x 4" } \repeat volta 4 { hhc8 sn hhc sn hhc sn hhc sn | \textEndMark "x 4" } \repeat volta 2 { cymc8 sn hhc sn hhc sn hhc sn | hhc8 sn hhc sn hhc sn hhc sn | } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd4 bd bd bd | } \repeat volta 4 { bd4 bd bd bd | } \repeat volta 2 { bd4 bd bd bd | bd4 bd bd bd | } bd1 |
    }
  >>
  \layout { }
}
