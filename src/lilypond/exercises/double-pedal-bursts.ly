%% title: Bursts
%% instructions: Speed comes from short bursts without any tension, not from long and stiff measures. One beat of fast notes, then a real rest: shake the legs. Then half a measure. Add 2 bpm at a time, never more. Goal: 90 % at 150 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 3 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 3" } \break
    cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd16 bda bd bda bd4 s2 | } \repeat volta 2 { bd16 bda bd bda bd4 bda16 bd bda bd bda4 | } \repeat volta 3 { bd16 bda bd bda bd16 bda bd bda bd4 s4 | }
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    }
  >>
  \layout { }
}
