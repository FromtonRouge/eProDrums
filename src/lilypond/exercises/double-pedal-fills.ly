%% title: Hands, then feet
%% instructions: Fills with the four limbs: two and two, four and four, then in triplets. The hands do R L, the feet do R L. The first hit of the feet is often late: think of them as two more hands. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    cymr4 <cymr sn> cymr <cymr sn> | sn16 sn s8 sn16 sn s8 sn16 sn s8 sn16 sn s8 | \break
    cymr4 <cymr sn> cymr <cymr sn> | sn16 sn sn sn s4 tomh16 tomh tomh tomh s4 | \break
    cymr4 <cymr sn> cymr <cymr sn> | \tuplet 3/2 { sn8 sn s } \tuplet 3/2 { tomh8 tomh s } \tuplet 3/2 { tomml8 tomml s } \tuplet 3/2 { tomfl8 tomfl s } | \break
    cymr4 <cymr sn> cymr <cymr sn> | sn16 sn s8 tomh16 tomh s8 tomml16 tomml s8 tomfl16 tomfl s8 | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | s4 bd16 bda bd bda s4 bd16 bda bd bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | \tuplet 3/2 { s4 bd8 } \tuplet 3/2 { s4 bd8 } \tuplet 3/2 { s4 bd8 } \tuplet 3/2 { s4 bd8 } |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | bd1 |
    }
  >>
  \layout { }
}
