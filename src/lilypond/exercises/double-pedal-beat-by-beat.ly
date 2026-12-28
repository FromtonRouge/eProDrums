%% title: Sixteenth notes: beat by beat
%% instructions: Four fast notes, then a stop on the next click. The note which stops must be as strong as the other ones. Then the fast part moves in the measure, and becomes longer. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 65
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd16 bda bd bda bd4 bda16 bd bda bd bda4 | bd16 bda bd bda bd4 bda16 bd bda bd bda4 |
    bd4 bda16 bd bda bd bda4 bd16 bda bd bda | bd4 bda16 bd bda bd bda4 bd16 bda bd bda |
    bd16 bda bd bda bd16 bda bd bda bd4 bda | bd16 bda bd bda bd16 bda bd bda bd4 bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd4 | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd4 |
    }
  >>
  \layout { }
}
