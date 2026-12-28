%% title: Bursts
%% instructions: Speed comes from short bursts without any tension, not from long and stiff measures. One beat of fast notes, then a real rest: shake the legs. Then half a measure. Add 2 bpm at a time, never more. Goal: 90 % at 150 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 90
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd16 bda bd bda bd4 s2 | bd16 bda bd bda bd4 s2 |
    bd16 bda bd bda bd4 bda16 bd bda bd bda4 | bd16 bda bd bda bd4 bda16 bd bda bd bda4 |
    bd16 bda bd bda bd16 bda bd bda bd4 s4 | bd16 bda bd bda bd16 bda bd bda bd4 s4 |
    bd16 bda bd bda bd16 bda bd bda bd4 s4 | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    }
  >>
  \layout { }
}
