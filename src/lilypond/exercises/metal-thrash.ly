%% title: Metal: the thrash beat
%% instructions: The snare is between the clicks, after each bass drum. Play it first very slowly: bass drum and hi-hat, snare and hi-hat, and nothing else. Then the hi-hat only plays with the bass drum, to go faster. Goal: 90 % at 160 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 100
    hhc8 <hhc sn> hhc <hhc sn> hhc <hhc sn> hhc <hhc sn> | hhc8 <hhc sn> hhc <hhc sn> hhc <hhc sn> hhc <hhc sn> | hhc8 <hhc sn> hhc <hhc sn> hhc <hhc sn> hhc <hhc sn> | hhc8 <hhc sn> hhc <hhc sn> hhc <hhc sn> hhc <hhc sn> | \break
    hhc8 sn hhc sn hhc sn hhc sn | hhc8 sn hhc sn hhc sn hhc sn | hhc8 sn hhc sn hhc sn hhc sn | hhc8 sn hhc sn hhc sn hhc sn | \break
    cymc8 sn hhc sn hhc sn hhc sn | hhc8 sn hhc sn hhc sn hhc sn | cymc8 sn hhc sn hhc sn hhc sn | hhc8 sn hhc sn hhc sn hhc sn | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd |
    bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd |
    bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | bd4 bd bd bd | bd1 |
    }
  >>
  \layout { }
}
