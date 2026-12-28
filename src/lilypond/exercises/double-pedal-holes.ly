%% title: Sixteenth notes with a hole
%% instructions: One note of the four is missing: the last one, the third, the second, then the first. The foot which has nothing to play makes the movement without touching the pedal: the other one does not change. Goal: 90 % at 95 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd16 bda bd s bd16 bda bd s bd16 bda bd s bd16 bda bd s | bd16 bda bd s bd16 bda bd s bd16 bda bd s bd16 bda bd s |
    bd16 bda s bda bd16 bda s bda bd16 bda s bda bd16 bda s bda | bd16 bda s bda bd16 bda s bda bd16 bda s bda bd16 bda s bda |
    bd16 s bd bda bd16 s bd bda bd16 s bd bda bd16 s bd bda | bd16 s bd bda bd16 s bd bda bd16 s bd bda bd16 s bd bda |
    s16 bda bd bda s16 bda bd bda s16 bda bd bda s16 bda bd bda | s16 bda bd bda s16 bda bd bda s16 bda bd bda s16 bda bd bda |
    }
  >>
  \layout { }
}
