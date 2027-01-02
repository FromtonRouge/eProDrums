%% title: Double strokes with accents and ghost notes
%% instructions: Follow the hands: R is the right one, L the left one. An accent, then the same hand plays softly. Or the reverse. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn16^"R"-> sn^"R" sn^"L" sn^"L" sn16^"R" sn^"R"-> sn^"L" sn^"L"-> sn4^"R" \tuplet 3/2 { sn8^"L" sn^"L" sn^"R"-> } | \tuplet 3/2 { sn8^"L" sn^"L" sn^"R"-> } sn16^"L"-> sn^"L" sn^"R" sn^"R" sn8^"L" sn^"R" \tuplet 3/2 { sn8^"L"-> sn^"R" sn^"R" } | \break
    \tuplet 3/2 { sn8^"L"-> sn^"R" sn^"R" } sn8^"L" sn^"R" \ghost sn16^"L" sn^"L"-> \ghost sn^"R" sn^"R"-> sn16^"L"-> \ghost sn^"L" sn^"R"-> \ghost sn^"R" | sn4^"L" \tuplet 3/2 { sn8^"R"-> sn^"L" sn^"L" } sn16^"R"-> \ghost sn^"R" sn^"L"-> \ghost sn^"L" sn16^"R" sn^"R"-> sn^"L" sn^"L"-> | \break
    sn16^"R"-> \ghost sn^"R" sn^"L"-> \ghost sn^"L" \tuplet 3/2 { sn8^"R" sn^"R" sn^"L"-> } \tuplet 3/2 { sn8^"R"-> \ghost sn^"L" \ghost sn^"L" } sn4^"R" | sn8^"L" sn^"R" sn16^"L"-> \ghost sn^"L" sn^"R"-> \ghost sn^"R" sn16^"L"-> sn^"L" sn^"R" sn^"R" \ghost sn16^"L" sn^"L"-> \ghost sn^"R" sn^"R"-> | \break
    \tuplet 3/2 { sn8^"L"-> \ghost sn^"R" \ghost sn^"R" } \ghost sn16^"L" sn^"L"-> \ghost sn^"R" sn^"R"-> sn16^"L" sn^"L"-> sn^"R" sn^"R"-> sn8^"L" sn^"R" | \ghost sn16^"L" sn^"L"-> \ghost sn^"R" sn^"R"-> \tuplet 3/2 { sn8^"L"-> \ghost sn^"R" \ghost sn^"R" } \tuplet 3/2 { sn8^"L"-> sn^"R" sn^"R" } sn4^"L" |
    \bar "|."
  }
  \layout { }
}
