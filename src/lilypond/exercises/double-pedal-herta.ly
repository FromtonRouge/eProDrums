%% title: Short and long: the herta
%% instructions: Two fast hits and two slower ones in the same beat: R L R L with the rhythm short, short, long, long. Many fast fills are made with it. Learn it slowly with the voice: digga-dum-dum. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 55
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd32 bda bd16 bda8 bd4 bd32 bda bd16 bda8 bd4 | bd32 bda bd16 bda8 bd4 bd32 bda bd16 bda8 bd4 |
    bd32 bda bd16 bda8 bd4 bd32 bda bd16 bda8 bd4 | bd32 bda bd16 bda8 bd4 bd32 bda bd16 bda8 bd4 |
    bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 | bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 |
    bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 | bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 bd32 bda bd16 bda8 |
    }
  >>
  \layout { }
}
