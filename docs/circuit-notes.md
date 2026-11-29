# Circuit notes

Source: "Technical Service Information for Rogue, model 342A" (specifications, alignment
procedure, parts list, schematic of boards 1 and 2). Component references below are from that schematic.

| Block | What the schematic shows | Model |
|---|---|---|
| Keyboard | Resistor string in U1B's feedback loop, 1 V/octave, 2.58 V across 32 keys | Lowest held key wins. One trigger bus, so no retrigger while a key is held. |
| Glide | R13 (1M audio) + R12 into C3 (1 uF), buffered by U1A | RC lag, time constant 1 ms to 1 s (manual: 5 ms to 2.3 s). C3 holds the pitch after release. |
| Pitch sum | U2A: tune +/-3 st, wheel +/-7 st, octave switch, osc modulation via R27 | Summed in semitones. |
| Oscillators | Shared exponential converter U7, saw cores C22/C16 reset by Q7/Q6, falling ramp 12 V to 0 V. Comparators U11B (6 V) and U9B (~10 V) make a 50% square and a narrow pulse | PolyBLEP ramp and pulses at 4x oversampling. Osc 2 pulse width 17% (manual: "85% duty"). Free running, with a slow drift of about a cent. |
| Interval | R86 through R85 into osc 2's converter; R84 in parallel when synced; R83 from CONTOUR AMT when contoured | -2 to +14 st (16 st). Sync on: 4 octaves. Contoured: contour sweeps up to 4 octaves. |
| Sync | Q16 resets osc 2's capacitor on osc 1's reset pulse | Hard sync, band-limited. |
| Noise | 5837 digital noise through R29-R32, C8, C9 (a pinking network), gain of 4 in U4A | Binary noise through the same network as a bilinear biquad: pink noise. |
| Mixer | U4B: 10k sliders into 100k (oscillators) and 51k (noise), 300k feedback. Gain of 3 on a 12 V p-p wave | Clips at the +/-12 V rails above roughly 6 on one oscillator: the OVERDRIVE region. |
| Filter | Four-stage transistor ladder (Q9-Q14, U14, 0.027 uF), input attenuated 1:431, differential output x7.5 (U17A) back through EMPHASIS R129 (50k audio, as a rheostat) into R128 | Four tanh stages scaled to 2Vt, trapezoidal integration, feedback solved with Newton's method (no delay in the loop). Loop gain 7.5 / (1 + R129/1k): self-oscillation from about 8 on the slider. No bass compensation, so the passband drops as emphasis rises. Checked against the D'Angelo/Valimaki model in ddiakopoulos/MoogLadders: identical without resonance, slightly less peaking with (that model has a one-sample delay in its feedback). |
| Cutoff | Sum into R64: slider +/-5.5 oct, contour 6.3 oct, keyboard track 0-100%, modulation +/-2 oct | Centre chosen so the filter regenerates at 740 Hz at full emphasis (manual figure). |
| Contour | One generator for filter and VCA: C24 (6.8 uF) charged through ATTACK towards +11.5 V until it reaches 4.8 V, then discharged through DECAY towards -0.5 V. SUSTAIN holds 4.8 V while a key is down | Same, with manual times (4 ms-6 s, 10 ms-20 s). |
| VCA | 3080 OTA; control current through Q15 and R147. CONTOUR, KEYED (gate with ~0.5 ms RC) or BYPASS | tanh OTA. Q15's base-emitter drop closes the VCA below about 0.6 V of contour. |
| Modulation | U5A triangle/square 0.3-31 Hz, sample & hold of noise clocked by the square (Q3/Q4), mod wheel, switches to oscillators (18 st p-p) and filter (4 oct p-p). AUTO TRIG feeds the square to the trigger bus | Same. |
| Output | 10k volume pot, U17B | 1 V at the jack = 0.6 full scale. A full-level sawtooth comes out at about 0 dBm (manual: -2 dBm). |

Deliberately left out: audio input, CV/trigger jacks, tuning errors at the top of the range (the HI END trims).

The 342A document is `reference/Rogue 342A technical service information.pdf`.
