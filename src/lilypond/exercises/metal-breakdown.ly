%% title: Metal: the breakdown
%% instructions: Slow and very heavy: the snare is only on the 3 and the bass drum follows the guitars. The silences are as important as the hits: count the sixteenth notes in your head during the rests. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    cymc4 cymc <cymc sn> cymc | cymc4 cymc <cymc sn> cymc | \break
    cymc4 cymc <cymc sn> cymc | cymc4 cymc <cymc sn> cymc | \break
    cymc4 cymc <cymc sn> cymc | cymc4 cymc <cymc sn> cymc | \break
    cymc4 cymc <cymc sn> cymc | cymc4 cymc <cymc sn> cymc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8. bd16 s8 bd s4 bd8 bd | bd8. bd16 s8 bd s4 bd8 bd |
    bd8. bd16 s8 bd s4 bd8 bd | bd8. bd16 s8 bd s4 bd8 bd |
    bd16 bd s8 s8. bd16 s4 bd16 bd s8 | bd8. bd16 s8 bd s4 bd16 bd bd8 |
    bd16 bd s8 s8. bd16 s4 bd16 bd s8 | bd8. bd16 s8 bd s4 bd16 bd bd8 |
    }
  >>
  \layout { }
}
