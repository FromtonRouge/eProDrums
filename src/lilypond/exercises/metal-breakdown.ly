%% title: Metal: the breakdown
%% instructions: Slow and very heavy: the snare is only on the 3 and the bass drum follows the guitars. The silences are as important as the hits: count the sixteenth notes in your head during the rests. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70
    \repeat volta 4 { cymc4 cymc <cymc sn> cymc | \textEndMark "x 4" } \repeat volta 2 { cymc4 cymc <cymc sn> cymc | cymc4 cymc <cymc sn> cymc | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd8. bd16 s8 bd s4 bd8 bd | } \repeat volta 2 { bd16 bd s8 s8. bd16 s4 bd16 bd s8 | bd8. bd16 s8 bd s4 bd16 bd bd8 | }
    }
  >>
  \layout { }
}
