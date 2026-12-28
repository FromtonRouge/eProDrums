%% title: Rock: shuffle
%% instructions: Each beat has three parts, and the hand plays the first and the last one: long, short, long, short. It is the beat of the blues and of the old rock. Sing it before you play it. The last hit is late and light, not in the middle. Goal: 90 % at 115 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 80
    \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \break
    \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \break
    \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \break
    \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \break
    \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \break
    \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } \tuplet 3/2 { hhc8 r hhc } \tuplet 3/2 { <hhc sn>8 r hhc } | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd s | bd4 s bd s |
    bd4 s bd s | bd4 s bd s |
    bd4 s \tuplet 3/2 { bd8 s bd } s4 | bd4 s \tuplet 3/2 { bd8 s bd } s4 |
    bd4 s \tuplet 3/2 { bd8 s bd } s4 | bd4 s \tuplet 3/2 { bd8 s bd } s4 |
    \tuplet 3/2 { bd8 s bd } s4 \tuplet 3/2 { bd8 s bd } s4 | \tuplet 3/2 { bd8 s bd } s4 \tuplet 3/2 { bd8 s bd } s4 |
    \tuplet 3/2 { bd8 s bd } s4 \tuplet 3/2 { bd8 s bd } s4 | \tuplet 3/2 { bd8 s bd } s4 \tuplet 3/2 { bd8 s bd } s4 | bd1 |
    }
  >>
  \layout { }
}
