%% title: Sixteenth notes with a hole
%% instructions: One note of the four is missing: the last one, the third, the second, then the first. The foot which has nothing to play makes the movement without touching the pedal: the other one does not change. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \break
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd16 bda bd s bd16 bda bd s bd16 bda bd s bd16 bda bd s | } \repeat volta 2 { bd16 bda s bda bd16 bda s bda bd16 bda s bda bd16 bda s bda | }
    \repeat volta 2 { bd16 s bd bda bd16 s bd bda bd16 s bd bda bd16 s bd bda | } \repeat volta 2 { s16 bda bd bda s16 bda bd bda s16 bda bd bda s16 bda bd bda | }
    }
  >>
  \layout { }
}
