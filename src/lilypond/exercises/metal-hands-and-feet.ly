%% title: Metal: fills with the hands and the feet
%% instructions: Two hits with the hands, two with the feet: R L R L. Then the hands move between the snare and the toms while the feet do not change. All the hits have the same distance, and the same volume. With a single pedal, play it slowly. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 2 { sn8 sn s4 sn8 sn s4 | } \repeat volta 2 { sn16 sn s8 sn16 sn s8 sn4 sn | } \repeat volta 2 { sn16 sn s8 sn16 sn s8 sn16 sn s8 sn16 sn s8 | } \repeat volta 2 { sn16 tomfl s8 tomh16 tomfl s8 sn16 tomfl s8 sn16 sn s8 | }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { s4 bd8 bda s4 bd8 bda | } \repeat volta 2 { s8 bd16 bda s8 bd16 bda s2 | } \repeat volta 2 { s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | } \repeat volta 2 { s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | }
    }
  >>
  \layout { }
}
