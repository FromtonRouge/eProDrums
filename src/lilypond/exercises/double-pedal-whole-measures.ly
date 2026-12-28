%% title: Sixteenth notes: whole measures
%% instructions: One measure of eighth notes to rest, one of sixteenth notes. The feet do not move more when they are faster: only the ankles work. Breathe out during the fast measure. Goal: 90 % at 110 bpm.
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
    bd8 bda bd bda bd bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda |
    }
  >>
  \layout { }
}
